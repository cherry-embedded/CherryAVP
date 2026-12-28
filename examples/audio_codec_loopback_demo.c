/* SPDX-License-Identifier: Apache-2.0 */
#include "audio_codec.h"
#include "tlsf_port.h"

#define CHECK(expr) do { if (!(expr)) { printf("Failed: %s\n", #expr); goto done; } } while (0)

static int loopback(const audio_codec_enc_config_t *cfg, uint32_t samples, uint32_t expected_bytes)
{
    static int16_t pcm[8192], decoded[8192];
    static uint8_t packet[16392], first[16392];
    audio_codec_dec_config_t dc = { .codec_type = cfg->codec_type };
    audio_codec_enc_handle_t encoder = audio_codec_enc_open(cfg);
    audio_codec_dec_handle_t decoder = NULL;
    audio_codec_enc_in_frame_t in = { .buffer = pcm, .samples_per_channel = samples };
    audio_codec_enc_out_frame_t out = { .buffer = packet };
    audio_codec_dec_in_frame_t encoded = { .buffer = packet };
    audio_codec_dec_out_frame_t result = { .buffer = decoded, .size = sizeof(decoded) };
    int ret = 1;

    CHECK(encoder);
    for (unsigned i = 0; i < sizeof(pcm) / sizeof(pcm[0]); i++) {
        pcm[i] = (int16_t)(((int)(i % 64) - 32) * 512);
    }
    CHECK(audio_codec_enc_frame(encoder, &in, &out) == AVP_EBUFFER && out.packet_size == 0);
    out.size = sizeof(packet);
    CHECK(audio_codec_enc_frame(encoder, &in, &out) == AVP_OK && out.packet_size > 0);
    uint32_t bytes = out.packet_size;
    memcpy(first, packet, bytes);
    CHECK(audio_codec_enc_reset(encoder) == AVP_OK);
    CHECK(audio_codec_enc_frame(encoder, &in, &out) == AVP_OK);
    CHECK(bytes == out.packet_size && memcmp(first, packet, bytes) == 0);
    CHECK(!expected_bytes || bytes == expected_bytes);

    unsigned channels = 1;
    switch (cfg->codec_type) {
        case AUDIO_CODEC_ID_G711_ALAW:
        case AUDIO_CODEC_ID_G711_ULAW:
            dc.g711_config = cfg->g711_config;
            dc.g711_config.format = cfg->codec_type == AUDIO_CODEC_ID_G711_ALAW ? G711_FORMAT_ALAW : G711_FORMAT_MULAW;
            CHECK(packet[32] == (cfg->codec_type == AUDIO_CODEC_ID_G711_ALAW ? 0xd5 : 0xff));
            break;
        case AUDIO_CODEC_ID_G722:
            dc.g722_config = cfg->g722_config;
            break;
        case AUDIO_CODEC_ID_IMA_ADPCM:
            dc.adpcm_config = cfg->adpcm_config;
            channels = cfg->adpcm_config.channels;
            break;
        case AUDIO_CODEC_ID_VORBIS:
            CHECK(bytes >= 27 && !memcmp(packet, "OggS", 4) && (packet[5] & 2));
            out.size = 1;
            CHECK(audio_codec_enc_frame(encoder, NULL, &out) == AVP_EBUFFER && out.packet_size == 0);
            out.size = sizeof(packet);
            CHECK(audio_codec_enc_frame(encoder, NULL, &out) == AVP_OK && out.packet_size >= 27);
            CHECK(!memcmp(packet, "OggS", 4) && (packet[5] & 4));
            CHECK(audio_codec_enc_frame(encoder, NULL, &out) == AVP_OK && out.packet_size == 0);
            ret = 0;
            goto done;
        case AUDIO_CODEC_ID_AMR:
            dc.amr_config.format = AMR_FORMAT_NB;
            break;
        case AUDIO_CODEC_ID_ALAC:
            dc.alac_config = *cfg->alac_config.decoder_config;
            channels = cfg->alac_config.channels;
            break;
        case AUDIO_CODEC_ID_OPUS:
            dc.opus_config.sample_rate = cfg->opus_config.sample_rate;
            dc.opus_config.channels = cfg->opus_config.channels;
            break;
        case AUDIO_CODEC_ID_FLAC:
            /* Input shorter than one block. Only metadata is available until drain. */
            CHECK(bytes >= 8 + FLAC_STREAMINFO_SIZE && !memcmp(packet, "fLaC", 4));
            memcpy(dc.flac_config.streaminfo, packet + 8, FLAC_STREAMINFO_SIZE);
            dc.flac_config.streaminfo_size = FLAC_STREAMINFO_SIZE;
            channels = cfg->flac_config.channels;
            out.size = 1;
            CHECK(audio_codec_enc_frame(encoder, NULL, &out) == AVP_EBUFFER && out.packet_size == 0);
            out.size = sizeof(packet);
            CHECK(audio_codec_enc_frame(encoder, NULL, &out) == AVP_OK && out.packet_size > 0);
            bytes = out.packet_size;
            break;
        default:
            goto done;
    }
    encoded.size = bytes;
    decoder = audio_codec_dec_open(&dc);
    CHECK(decoder);
    CHECK(audio_codec_dec_frame(decoder, &encoded, &result) == AVP_OK);
    CHECK(result.samples_per_channel == samples && result.pcm_size == samples * channels * sizeof(int16_t));
    if (cfg->codec_type == AUDIO_CODEC_ID_FLAC || cfg->codec_type == AUDIO_CODEC_ID_ALAC) {
        CHECK(memcmp(pcm, decoded, result.pcm_size) == 0);
    }
    /* Replaying the same packet after reset must reproduce the first PCM frame. */
    uint32_t pcm_size = result.pcm_size;
    memcpy(first, decoded, pcm_size);
    CHECK(audio_codec_dec_reset(decoder) == AVP_OK);
    encoded.consumed_size = 0;
    memset(decoded, 0, pcm_size);
    result.pcm_size = 0;
    CHECK(audio_codec_dec_frame(decoder, &encoded, &result) == AVP_OK);
    CHECK(result.pcm_size == pcm_size && memcmp(first, decoded, pcm_size) == 0);
    CHECK(audio_codec_enc_frame(encoder, NULL, &out) == AVP_OK && out.packet_size == 0);
    ret = 0;
done:
    audio_codec_dec_close(decoder);
    audio_codec_enc_close(encoder);
    return ret;
}

int main(void)
{
    audio_codec_enc_config_t cfg = {
        .g711_config = { .sample_rate = 8000, .channels = 1 },
        .g722_config = { .sample_rate = 16000, .channels = 1, .packed = 1 },
        .adpcm_config = { .sample_rate = 16000, .channels = 2, .block_align = 512 },
        .opus_config = { .sample_rate = 16000, .channels = 1 },
        .flac_config = { .sample_rate = 16000, .channels = 2, .block_size = 512, .compression_level = 5 }
    };
    avp_mem_init();
    uint32_t free_before = avp_mem_free_size();

    cfg.codec_type = AUDIO_CODEC_ID_G711_ALAW;
    CHECK(loopback(&cfg, 160, 160) == 0);
    cfg.codec_type = AUDIO_CODEC_ID_G711_ULAW;
    CHECK(loopback(&cfg, 160, 160) == 0);
    cfg.codec_type = AUDIO_CODEC_ID_G722;
    for (unsigned bits = 6; bits <= 8; bits++) {
        cfg.g722_config.bitrate = bits * 8000;
        CHECK(loopback(&cfg, 320, 20 * bits) == 0);
    }
    cfg.codec_type = AUDIO_CODEC_ID_IMA_ADPCM;
    CHECK(loopback(&cfg, 505, 512) == 0);
    cfg.codec_type = AUDIO_CODEC_ID_OPUS;
    CHECK(loopback(&cfg, 320, 0) == 0);
    cfg.codec_type = AUDIO_CODEC_ID_FLAC;
    CHECK(loopback(&cfg, 320, 0) == 0);
    cfg.codec_type = AUDIO_CODEC_ID_VORBIS;
    cfg.vorbis_config = (vorbis_enc_config_t){ .sample_rate = 44100, .channels = 2, .quality = 0.4f };
    CHECK(loopback(&cfg, 1024, 0) == 0);
    cfg.codec_type = AUDIO_CODEC_ID_AMR;
    static const uint16_t rates[] = { 4750, 5150, 5900, 6700, 7400, 7950, 10200, 12200 };
    for (unsigned i = 0; i < 8; i++) {
        cfg.amr_config.bitrate = rates[i];
        CHECK(loopback(&cfg, AMR_NB_SAMPLES, 0) == 0);
    }
    alac_dec_config_t cookie = { 0 };
    cfg.codec_type = AUDIO_CODEC_ID_ALAC;
    cfg.alac_config.sample_rate = 44100;
    cfg.alac_config.decoder_config = &cookie;
    for (unsigned ch = 1; ch <= 2; ch++) {
        cfg.alac_config.channels = ch;
        CHECK(loopback(&cfg, 1, 0) == 0);
        CHECK(loopback(&cfg, 320, 0) == 0);
        CHECK(loopback(&cfg, 4096, 0) == 0);
    }
    CHECK(avp_mem_free_size() == free_before);
    printf("Audio codec loopback passed\n");
    return 0;
done:
    return 1;
}
