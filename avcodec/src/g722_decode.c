/*
 * Copyright (c) 2026, sakumisu
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include "g722_common.h"

static const int32_t g722_qm5[32] = {
    -280, -280, -23352, -17560,
    -14120, -11664, -9752, -8184,
    -6864, -5712, -4696, -3784,
    -2960, -2208, -1520, -880,
    23352, 17560, 14120, 11664,
    9752, 8184, 6864, 5712,
    4696, 3784, 2960, 2208,
    1520, 880, 280, -280
};

static const int32_t g722_qm6[64] = {
    -136, -136, -136, -136,
    -24808, -21904, -19008, -16704,
    -14984, -13512, -12280, -11192,
    -10232, -9360, -8576, -7856,
    -7192, -6576, -6000, -5456,
    -4944, -4464, -4008, -3576,
    -3168, -2776, -2400, -2032,
    -1688, -1360, -1040, -728,
    24808, 21904, 19008, 16704,
    14984, 13512, 12280, 11192,
    10232, 9360, 8576, 7856,
    7192, 6576, 6000, 5456,
    4944, 4464, 4008, 3576,
    3168, 2776, 2400, 2032,
    1688, 1360, 1040, 728,
    432, 136, -432, -136
};

static uint64_t g722_decode_sample_count(const g722_state_t *state,
                                         uint32_t input_size)
{
    uint64_t code_count;

    if (state->packed != 0u) {
        code_count = (state->bits + (uint64_t)input_size * 8u) /
                     (uint32_t)state->bits_per_code;
    } else {
        code_count = input_size;
    }

    return state->eight_k != 0u ? code_count : code_count * 2u;
}

static uint32_t g722_decode_samples(g722_state_t *state,
                                    int16_t *pcm,
                                    const uint8_t *input,
                                    uint32_t input_size)
{
    int32_t rlow;
    int32_t ihigh;
    int32_t rhigh = 0;
    int32_t xout1;
    int32_t xout2;
    int32_t wd1;
    int32_t wd2;
    int32_t code;
    uint32_t outlen = 0u;
    uint32_t i;
    uint32_t j;

    for (j = 0u; j < input_size || state->bits >= state->bits_per_code;) {
        if (state->packed != 0u) {
            if (state->bits < state->bits_per_code) {
                state->bit_buffer |= (uint32_t)input[j++] << state->bits;
                state->bits = (uint8_t)(state->bits + 8u);
            }
            code = (int32_t)(state->bit_buffer & ((1u << state->bits_per_code) - 1u));
            state->bit_buffer >>= state->bits_per_code;
            state->bits = (uint8_t)(state->bits - state->bits_per_code);
        } else {
            code = input[j++];
        }

        switch (state->bits_per_code) {
            default:
            case 8u:
                wd1 = code & 0x3f;
                ihigh = (code >> 6) & 0x03;
                wd2 = g722_qm6[wd1];
                wd1 >>= 2;
                break;
            case 7u:
                wd1 = code & 0x1f;
                ihigh = (code >> 5) & 0x03;
                wd2 = g722_qm5[wd1];
                wd1 >>= 1;
                break;
            case 6u:
                wd1 = code & 0x0f;
                ihigh = (code >> 4) & 0x03;
                wd2 = g722_qm4[wd1];
                break;
        }

        wd2 = (state->band[0].det * wd2) >> 15;
        rlow = state->band[0].s + wd2;
        if (rlow > 16383) {
            rlow = 16383;
        } else if (rlow < -16384) {
            rlow = -16384;
        }

        g722_update_low(state, (unsigned)wd1);
        if (state->eight_k == 0u) {
            rhigh = g722_update_high(state, (unsigned)ihigh);
            if (rhigh > 16383) {
                rhigh = 16383;
            } else if (rhigh < -16384) {
                rhigh = -16384;
            }
        }

        if (state->eight_k != 0u) {
            pcm[outlen++] = g722_saturate_int16(rlow * 2);
        } else {
            for (i = 0u; i < 22u; i++) {
                state->x[i] = state->x[i + 2u];
            }
            state->x[22] = rlow + rhigh;
            state->x[23] = rlow - rhigh;

            xout1 = 0;
            xout2 = 0;
            for (i = 0u; i < 12u; i++) {
                xout2 += state->x[2u * i] * g722_qmf_coeffs[i];
                xout1 += state->x[2u * i + 1u] * g722_qmf_coeffs[11u - i];
            }
            pcm[outlen++] = g722_saturate_int16(xout1 >> 11);
            pcm[outlen++] = g722_saturate_int16(xout2 >> 11);
        }
    }

    return outlen;
}

audio_codec_dec_handle_t g722_pcm_decode_open(const g722_dec_config_t *config)
{
    return g722_create(config);
}

void g722_pcm_decode_close(audio_codec_dec_handle_t handle)
{
    avp_free(handle);
}

avp_status_t g722_pcm_decode_reset(audio_codec_dec_handle_t handle)
{
    g722_state_t *decoder = (g722_state_t *)handle;

    if (decoder == NULL) {
        return AVP_EINVAL;
    }

    g722_init(decoder, decoder->sample_rate, decoder->bitrate, decoder->packed);
    return AVP_OK;
}

avp_status_t g722_pcm_decode_frame(audio_codec_dec_handle_t handle,
                                   audio_codec_dec_in_frame_t *in_frame,
                                   audio_codec_dec_out_frame_t *out_frame)
{
    g722_state_t *decoder = handle;
    uint32_t samples;
    uint64_t require_size;

    if (decoder == NULL ||
        in_frame == NULL || out_frame == NULL ||
        in_frame->buffer == NULL || out_frame->buffer == NULL) {
        return AVP_EINVAL;
    }

    in_frame->consumed_size = 0u;
    out_frame->require_size = 0u;
    out_frame->pcm_size = 0u;

    require_size = g722_decode_sample_count(decoder, in_frame->size) * sizeof(int16_t);
    if (require_size > UINT32_MAX) {
        return AVP_ERANGE;
    }
    if (out_frame->size < require_size) {
        out_frame->require_size = (uint32_t)require_size;
        return AVP_EBUFFER;
    }

    samples = g722_decode_samples(decoder,
                                  out_frame->buffer,
                                  in_frame->buffer,
                                  in_frame->size);

    out_frame->sample_rate = decoder->sample_rate;
    out_frame->bitrate = decoder->bitrate / 1000u;
    out_frame->samples_per_channel = samples;
    out_frame->duration_ms = audio_codec_calc_duration_ms(samples,
                                                          decoder->sample_rate);
    out_frame->channels = 1u;
    out_frame->bits_per_sample = 16u;
    out_frame->pcm_size = samples * (uint32_t)sizeof(int16_t);
    in_frame->consumed_size = in_frame->size;

    return AVP_OK;
}
