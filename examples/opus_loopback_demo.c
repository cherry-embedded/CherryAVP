/* SPDX-License-Identifier: Apache-2.0 */
#include "opus_codec.h"
#include "tlsf_port.h"

static int test_stream(uint32_t rate, uint8_t channels)
{
    static const uint8_t durations_x2[] = { 5, 10, 20, 40, 80, 120 };
    static const uint8_t invalid_durations_x2[] = { 15, 160, 200, 240 };
    static int16_t pcm[OPUS_CODEC_MAX_PACKET_SAMPLES * OPUS_CODEC_MAX_CHANNELS];
    static int16_t decoded[OPUS_CODEC_MAX_FRAME_SAMPLES * OPUS_CODEC_MAX_CHANNELS];
    uint8_t packet[1500];
    audio_codec_enc_in_frame_t enc_in = { .buffer = pcm, .samples_per_channel = 1 };
    audio_codec_enc_out_frame_t enc_out = { .buffer = packet, .size = sizeof(packet), .packet_size = 1 };
    opus_enc_config_t cfg = { .sample_rate = rate, .channels = channels,
                              .enable_vbr = true, .enable_dtx = true };
    opus_dec_config_t dc = { .sample_rate = rate, .channels = channels };
    audio_codec_enc_handle_t encoder = opus_pcm_encode_open(&cfg);
    audio_codec_dec_handle_t decoder = opus_pcm_decode_open(&dc);
    int result = 1;

    if (!encoder || !decoder) {
        goto done;
    }
    for (unsigned i = 0; i < sizeof(pcm) / sizeof(pcm[0]); i++) {
        pcm[i] = (int16_t)(((int)(i / channels) % 64 - 32) * 256);
    }

    avp_status_t status = opus_pcm_encode_frame(encoder, &enc_in, &enc_out);
    if (status != AVP_EINVAL || enc_out.packet_size != 0) {
        goto done;
    }
    for (unsigned i = 0; i < sizeof(invalid_durations_x2); i++) {
        enc_in.samples_per_channel = rate * invalid_durations_x2[i] / 2000;
        enc_out.packet_size = 1;
        status = opus_pcm_encode_frame(encoder, &enc_in, &enc_out);
        if (status != AVP_EINVAL || enc_out.packet_size != 0) {
            goto done;
        }
    }
    enc_in.samples_per_channel = rate / 50;
    enc_out.size = 0;
    enc_out.packet_size = 1;
    status = opus_pcm_encode_frame(encoder, &enc_in, &enc_out);
    if (status != AVP_EBUFFER || enc_out.packet_size != 0) {
        goto done;
    }
    enc_out.size = sizeof(packet);
    for (unsigned i = 0; i < sizeof(durations_x2); i++) {
        uint32_t samples = rate * durations_x2[i] / 2000;
        enc_in.samples_per_channel = samples;
        if (opus_pcm_encode_reset(encoder) != AVP_OK || opus_pcm_decode_reset(decoder) != AVP_OK) {
            goto done;
        }
        for (unsigned frame = 0; frame < 4; frame++) {
            status = opus_pcm_encode_frame(encoder, &enc_in, &enc_out);
            if (status != AVP_OK || !enc_out.packet_size || enc_out.packet_size > enc_out.size) {
                goto done;
            }
            audio_codec_dec_in_frame_t in = { .buffer = enc_out.buffer, .size = enc_out.packet_size };
            audio_codec_dec_out_frame_t out = { .buffer = decoded, .size = 1 };
            if (opus_pcm_decode_frame(decoder, &in, &out) != AVP_EBUFFER || in.consumed_size != 0) {
                goto done;
            }
            out.size = sizeof(decoded);
            if (opus_pcm_decode_frame(decoder, &in, &out) != AVP_OK ||
                out.samples_per_channel != samples || out.pcm_size != samples * channels * sizeof(int16_t) ||
                in.consumed_size != enc_out.packet_size) {
                goto done;
            }
        }
    }
    result = 0;
done:
    opus_pcm_encode_close(encoder);
    opus_pcm_decode_close(decoder);
    return result;
}

int main(void)
{
    static const uint32_t rates[] = { 8000, 12000, 16000, 24000, 48000 };
    avp_mem_init();
    uint32_t initial = avp_mem_free_size();
    for (unsigned i = 0; i < sizeof(rates) / sizeof(rates[0]); i++) {
        for (uint8_t channels = 1; channels <= 2; channels++) {
            if (test_stream(rates[i], channels) != 0 || avp_mem_free_size() != initial) {
                printf("Opus loopback failed at %u Hz, %u channels\n", (unsigned)rates[i], channels);
                return 1;
            }
        }
    }
    puts("Opus loopback passed");
    return 0;
}
