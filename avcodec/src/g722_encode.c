/* SPDX-License-Identifier: Apache-2.0 */
#include "g722_common.h"

static uint32_t g722_encode_code(g722_state_t *state, const int16_t *pcm)
{
    static const int16_t thresholds[] = {
        35, 72, 110, 150, 190, 233, 276, 323, 370, 422,
        473, 530, 587, 650, 714, 786, 858, 940, 1023, 1121,
        1219, 1339, 1458, 1612, 1765, 1980, 2195, 2557, 2919
    };
    int32_t low = pcm[0] >> 1;
    int32_t high = 0;
    unsigned high_code = 3;

    if (!state->eight_k) {
        int32_t even = 0, odd = 0;
        memmove(state->x, state->x + 2, 22 * sizeof(state->x[0]));
        state->x[22] = pcm[0];
        state->x[23] = pcm[1];
        for (unsigned i = 0; i < 12; i++) {
            even += state->x[2 * i] * g722_qmf_coeffs[i];
            odd += state->x[2 * i + 1] * g722_qmf_coeffs[11 - i];
        }
        low = (even + odd) >> 14;
        high = (odd - even) >> 14;
    }

    int32_t error = g722_saturate_int16(low - state->band[0].s);
    int32_t magnitude = error < 0 ? ~error : error;
    unsigned index = 0;
    while (index < sizeof(thresholds) / sizeof(thresholds[0]) &&
           magnitude >= ((thresholds[index] * state->band[0].det) >> 12)) {
        index++;
    }
    unsigned low_code = error >= 0 ? 61 - index : (index < 2 ? 63 - index : 33 - index);
    g722_update_low(state, low_code >> 2);

    if (!state->eight_k) {
        error = g722_saturate_int16(high - state->band[1].s);
        magnitude = error < 0 ? ~error : error;
        high_code = error < 0 ? 1 : 3;
        if (magnitude >= ((564 * state->band[1].det) >> 12)) {
            high_code--;
        }
        g722_update_high(state, high_code);
    }
    return ((high_code << 6) | low_code) >> (8 - state->bits_per_code);
}

audio_codec_enc_handle_t g722_pcm_encode_open(const g722_enc_config_t *config)
{
    return g722_create(config);
}

void g722_pcm_encode_close(audio_codec_enc_handle_t handle)
{
    avp_free(handle);
}

avp_status_t g722_pcm_encode_reset(audio_codec_enc_handle_t handle)
{
    g722_state_t *state = handle;
    if (!state) {
        return AVP_EINVAL;
    }

    g722_init(state, state->sample_rate, state->bitrate, state->packed);
    return AVP_OK;
}

avp_status_t g722_pcm_encode_frame(audio_codec_enc_handle_t handle,
                                   const audio_codec_enc_in_frame_t *in_frame,
                                   audio_codec_enc_out_frame_t *out_frame)
{
    g722_state_t *state = handle;

    if (!out_frame) {
        return AVP_EINVAL;
    }

    out_frame->packet_size = 0;
    if (!state) {
        return AVP_EINVAL;
    }

    if (!in_frame) {
        if (state->bits) {
            if (!out_frame->buffer || !out_frame->size) {
                return AVP_EBUFFER;
            }
            out_frame->buffer[0] = (uint8_t)state->bit_buffer;
            out_frame->packet_size = 1;
            state->bit_buffer = state->bits = 0;
        }
        return AVP_OK;
    }

    uint32_t stride = state->eight_k ? 1u : 2u;
    uint32_t samples = in_frame->samples_per_channel;
    if (!in_frame->buffer || !out_frame->buffer || !samples || samples % stride) {
        return AVP_EINVAL;
    }

    uint32_t bytes = samples / stride;
    if (state->packed) {
        bytes = (uint32_t)(((uint64_t)bytes * state->bits_per_code + state->bits) / 8u);
    }

    if (bytes > out_frame->size) {
        return AVP_EBUFFER;
    }

    for (uint32_t i = 0; i < samples; i += stride) {
        uint32_t code = g722_encode_code(state, in_frame->buffer + i);
        if (state->packed) {
            state->bit_buffer |= code << state->bits;
            state->bits += state->bits_per_code;
            if (state->bits < 8) {
                continue;
            }
            code = state->bit_buffer;
            state->bit_buffer >>= 8;
            state->bits -= 8;
        }
        out_frame->buffer[out_frame->packet_size++] = (uint8_t)code;
    }
    return AVP_OK;
}
