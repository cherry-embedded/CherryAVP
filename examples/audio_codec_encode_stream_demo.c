/* SPDX-License-Identifier: Apache-2.0 */
#include "audio_codec.h"
#include "wav_container.h"
#include "tlsf_port.h"
#include <ogg/ogg.h>
#include <stdlib.h>

#define OPUS_PRE_SKIP 312u /* Audio mode, 6.5 ms in the 48 kHz Ogg time base. */
#define IMA_SAMPLES 505u

static int write_ogg(FILE *fp, ogg_stream_state *stream, uint8_t *data, long bytes,
                     int64_t number, int64_t position, int last)
{
    ogg_packet packet = { .packet = data, .bytes = bytes, .packetno = number,
                          .granulepos = position, .b_o_s = number == 0, .e_o_s = last };
    ogg_page page;
    if (ogg_stream_packetin(stream, &packet) != 0) {
        return -1;
    }
    while ((number < 2 || last) ? ogg_stream_flush(stream, &page) : ogg_stream_pageout(stream, &page)) {
        if (fwrite(page.header, 1, page.header_len, fp) != (size_t)page.header_len ||
            fwrite(page.body, 1, page.body_len, fp) != (size_t)page.body_len) {
            return -1;
        }
    }
    return 0;
}

static int write_opus_headers(FILE *fp, ogg_stream_state *stream, unsigned rate, unsigned channels)
{
    uint8_t head[19] = "OpusHead";
    uint8_t tags[16] = "OpusTags";
    head[8] = 1;
    head[9] = channels;
    AVP_SET_LE16(head + 10, OPUS_PRE_SKIP);
    AVP_SET_LE32(head + 12, rate);
    return write_ogg(fp, stream, head, sizeof(head), 0, 0, 0) ||
           write_ogg(fp, stream, tags, sizeof(tags), 1, 0, 0);
}

/* Compressed WAVEFORMATEX with a fact chunk and optional IMA samples per block. */
static int write_wav_header(FILE *fp, unsigned format, unsigned rate, unsigned channels,
                            uint64_t samples, uint64_t bytes)
{
    int ima = format == WAV_AUDIO_FORMAT_IMA_ADPCM;
    int g722 = format == WAV_AUDIO_FORMAT_G722;
    unsigned align = ima ? 256 * channels : (g722 ? 1 : channels);
    unsigned byte_rate = ima ? rate * align / IMA_SAMPLES : (g722 ? rate / 2 : rate * channels);
    uint8_t header[60] = "RIFF";
    unsigned size = ima ? 60 : 58;
    if (samples > UINT32_MAX || bytes + size + (bytes & 1) > UINT32_MAX || fseek(fp, 0, SEEK_SET)) {
        return -1;
    }
    AVP_SET_LE32(header + 4, size - 8 + bytes + (bytes & 1));
    memcpy(header + 8, "WAVEfmt ", 8);
    AVP_SET_LE32(header + 16, ima ? 20 : 18);
    AVP_SET_LE16(header + 20, format);
    AVP_SET_LE16(header + 22, channels);
    AVP_SET_LE32(header + 24, rate);
    AVP_SET_LE32(header + 28, byte_rate);
    AVP_SET_LE16(header + 32, align);
    AVP_SET_LE16(header + 34, (ima || g722) ? 4 : 8);
    if (ima) {
        AVP_SET_LE16(header + 36, 2);
        AVP_SET_LE16(header + 38, IMA_SAMPLES);
    }
    memcpy(header + size - 20, "fact", 4);
    AVP_SET_LE32(header + size - 16, 4);
    AVP_SET_LE32(header + size - 12, samples);
    memcpy(header + size - 8, "data", 4);
    AVP_SET_LE32(header + size - 4, bytes);
    return fwrite(header, 1, size, fp) == size ? 0 : -1;
}

static int encode(FILE *input, FILE *output, audio_codec_enc_handle_t encoder,
                  unsigned format, uint32_t codec, unsigned rate, unsigned channels, unsigned limit)
{
    int opus = codec == AUDIO_CODEC_ID_OPUS;
    static int16_t pcm[1024 * 2];
    static uint8_t packet[32768];
    audio_codec_enc_in_frame_t in = { .buffer = pcm };
    audio_codec_enc_out_frame_t out = { .buffer = packet, .size = sizeof(packet) };
    unsigned frame_size = format == WAV_AUDIO_FORMAT_IMA_ADPCM ? IMA_SAMPLES : 1024;
    unsigned stride = channels * sizeof(int16_t);
    uint64_t samples = 0, bytes = 0, frames = 0;
    ogg_stream_state ogg;
    int result = 1;

    if (codec == AUDIO_CODEC_ID_AMR) {
        frame_size = AMR_NB_SAMPLES;
        if (fwrite(AMR_NB_MAGIC, 1, AMR_NB_MAGIC_SIZE, output) != AMR_NB_MAGIC_SIZE) {
            return 1;
        }
    } else if (opus) {
        frame_size = rate / 50;
        if (ogg_stream_init(&ogg, 1)) {
            return 1;
        }
        if (write_opus_headers(output, &ogg, rate, channels)) {
            goto done;
        }
    } else if (format && write_wav_header(output, format, rate, channels, 0, 0)) {
        goto done;
    }

    for (;;) {
        size_t n = limit && frames >= limit ? 0 : fread(pcm, 1, frame_size * stride, input);
        if (ferror(input) || n % stride || (!n && !samples)) {
            fprintf(stderr, "Invalid or empty PCM input\n");
            goto done;
        }
        if (!n && !opus) {
            break;
        }
        samples += n / stride;
        in.samples_per_channel = n / stride;
        if (opus || codec == AUDIO_CODEC_ID_AMR || format == WAV_AUDIO_FORMAT_IMA_ADPCM) {
            in.samples_per_channel = frame_size;
        } else if (format == WAV_AUDIO_FORMAT_G722) {
            in.samples_per_channel += in.samples_per_channel & 1;
        }
        memset((uint8_t *)pcm + n, 0, in.samples_per_channel * stride - n);
        if (audio_codec_enc_frame(encoder, &in, &out) != AVP_OK) {
            fprintf(stderr, "Encode failed at frame %llu\n", (unsigned long long)frames);
            goto done;
        }
        frames++;
        if (opus) {
            /* Feed silence until the last input sample clears the encoder delay. */
            uint64_t end = samples * (48000 / rate) + OPUS_PRE_SKIP;
            uint64_t position = frames * 960;
            int last = n < frame_size * stride && position >= end;
            if (write_ogg(output, &ogg, packet, out.packet_size, frames + 1, last ? end : position, last)) {
                goto done;
            }
            if (last) {
                break;
            }
        } else {
            if (fwrite(packet, 1, out.packet_size, output) != out.packet_size) {
                goto done;
            }
            bytes += out.packet_size;
        }
    }
    do {
        if (audio_codec_enc_frame(encoder, NULL, &out) != AVP_OK ||
            fwrite(packet, 1, out.packet_size, output) != out.packet_size) {
            goto done;
        }
        bytes += out.packet_size;
    } while (out.packet_size);
    if (format && (((bytes & 1) && fputc(0, output) == EOF) ||
                   write_wav_header(output, format, rate, channels, samples, bytes))) {
        goto done;
    }
    printf("Encoded %llu samples per channel\n", (unsigned long long)samples);
    result = 0;
done:
    if (opus) {
        ogg_stream_clear(&ogg);
    }
    return result;
}

static int parse_number(const char *text, uint32_t *value)
{
    char *end;
    unsigned long long v = strtoull(text, &end, 10);
    if (*text < '0' || *text > '9' || *end || v > UINT32_MAX) {
        return 0;
    }
    *value = (uint32_t)v;
    return 1;
}

int main(int argc, char **argv)
{
    uint32_t rate, channels, limit = 0;
    unsigned format = 0;
    audio_codec_enc_config_t cfg = { 0 };
    if ((argc != 6 && argc != 7) || !parse_number(argv[4], &rate) || !rate || rate > 65535 ||
        !parse_number(argv[5], &channels) || !channels || channels > 2 ||
        (argc == 7 && !parse_number(argv[6], &limit)) || !strcmp(argv[2], argv[3])) {
        goto usage;
    }
    if (!strcmp(argv[1], "g711a") || !strcmp(argv[1], "g711u")) {
        int alaw = !strcmp(argv[1], "g711a");
        format = alaw ? WAV_AUDIO_FORMAT_ALAW : WAV_AUDIO_FORMAT_MULAW;
        cfg.codec_type = alaw ? AUDIO_CODEC_ID_G711_ALAW : AUDIO_CODEC_ID_G711_ULAW;
        cfg.g711_config = (g711_enc_config_t){ .sample_rate = rate, .channels = channels };
    } else if (!strcmp(argv[1], "g722") && rate == 16000 && channels == 1) {
        format = WAV_AUDIO_FORMAT_G722;
        cfg.codec_type = AUDIO_CODEC_ID_G722;
        cfg.g722_config = (g722_enc_config_t){ .sample_rate = rate, .channels = 1, .bitrate = 64000 };
    } else if (!strcmp(argv[1], "adpcm")) {
        format = WAV_AUDIO_FORMAT_IMA_ADPCM;
        cfg.codec_type = AUDIO_CODEC_ID_IMA_ADPCM;
        cfg.adpcm_config = (adpcm_enc_config_t){ .sample_rate = rate, .channels = channels, .block_align = 256 * channels };
    } else if (!strcmp(argv[1], "flac")) {
        cfg.codec_type = AUDIO_CODEC_ID_FLAC;
        cfg.flac_config = (flac_enc_config_t){ .sample_rate = rate, .channels = channels, .block_size = 1024, .compression_level = 5 };
    } else if (!strcmp(argv[1], "amr") && rate == AMR_NB_SAMPLE_RATE && channels == 1) {
        cfg.codec_type = AUDIO_CODEC_ID_AMR;
        cfg.amr_config.bitrate = 12200;
    } else if (!strcmp(argv[1], "vorbis")) {
        cfg.codec_type = AUDIO_CODEC_ID_VORBIS;
        cfg.vorbis_config = (vorbis_enc_config_t){ .sample_rate = rate, .channels = channels, .quality = 0.4f, .serial = 1 };
    } else if (!strcmp(argv[1], "opus")) {
        cfg.codec_type = AUDIO_CODEC_ID_OPUS;
        cfg.opus_config = (opus_enc_config_t){ .sample_rate = rate, .channels = channels, .enable_vbr = true };
    } else {
        goto usage;
    }
    avp_mem_init();
    audio_codec_enc_handle_t encoder = audio_codec_enc_open(&cfg);
    if (!encoder) {
        fprintf(stderr, "Cannot open %s encoder at %u Hz, %u channels\n", argv[1], rate, channels);
        return 1;
    }
    FILE *input = fopen(argv[2], "rb");
    FILE *output = input ? fopen(argv[3], "wb") : NULL;
    int result = 1;
    if (output) {
        result = encode(input, output, encoder, format, cfg.codec_type, rate, channels, limit);
        if (fclose(output)) {
            result = 1;
        }
    }
    if (input) {
        fclose(input);
    }
    audio_codec_enc_close(encoder);
    if (result) {
        fprintf(stderr, "Failed to encode %s to %s\n", argv[2], argv[3]);
    }
    return result;
usage:
    fprintf(stderr, "usage: %s <g711a|g711u|g722|adpcm|flac|opus|amr|vorbis> <input.pcm> <output> <rate> <channels> [frame_count]\n", argv[0]);
    return 1;
}
