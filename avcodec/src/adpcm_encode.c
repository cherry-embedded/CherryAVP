/* SPDX-License-Identifier: Apache-2.0 */
#include "adpcm_common.h"

typedef struct {
    adpcm_enc_config_t config;
    adpcm_ima_channel_state_t state[ADPCM_IMA_MAX_CHANNELS];
} adpcm_pcm_encoder_t;

static uint8_t adpcm_ima_encode_nibble(adpcm_ima_channel_state_t *state, int16_t sample)
{
    int32_t delta = sample - state->predictor;
    uint8_t code = delta < 0 ? 8u : 0u;
    int32_t step = adpcm_ima_step_table[state->step_index];

    if (delta < 0) {
        delta = -delta;
    }
    for (uint8_t bit = 4; bit; bit >>= 1) {
        if (delta >= step) {
            code |= bit;
            delta -= step;
        }
        step >>= 1;
    }
    /* Reconstruct the same predictor that the decoder will use. */
    adpcm_ima_decode_nibble(state, code);
    return code;
}

audio_codec_enc_handle_t adpcm_pcm_encode_open(const adpcm_enc_config_t *config)
{
    if (!config || !config->sample_rate || !config->channels ||
        config->channels > ADPCM_IMA_MAX_CHANNELS || !config->block_align ||
        config->block_align % (4u * config->channels) != 0u) {
        return NULL;
    }

    adpcm_pcm_encoder_t *encoder = avp_calloc(1, sizeof(*encoder));
    if (encoder) {
        encoder->config = *config;
    }
    return encoder;
}

void adpcm_pcm_encode_close(audio_codec_enc_handle_t handle)
{
    avp_free(handle);
}

avp_status_t adpcm_pcm_encode_reset(audio_codec_enc_handle_t handle)
{
    adpcm_pcm_encoder_t *encoder = handle;

    if (!encoder) {
        return AVP_EINVAL;
    }

    memset(encoder->state, 0, sizeof(encoder->state));
    return AVP_OK;
}

avp_status_t adpcm_pcm_encode_frame(audio_codec_enc_handle_t handle,
                                    const audio_codec_enc_in_frame_t *in_frame,
                                    audio_codec_enc_out_frame_t *out_frame)
{
    adpcm_pcm_encoder_t *encoder = handle;

    if (!out_frame) {
        return AVP_EINVAL;
    }

    out_frame->packet_size = 0u;

    if (!encoder || !in_frame) {
        return !encoder ? AVP_EINVAL : AVP_OK;
    }

    uint16_t channels = encoder->config.channels;
    uint16_t bytes = encoder->config.block_align;
    uint32_t samples = adpcm_ima_samples_per_block(bytes, channels);

    if (!in_frame->buffer || !out_frame->buffer || in_frame->samples_per_channel != samples) {
        return AVP_EINVAL;
    }

    if (out_frame->size < bytes) {
        return AVP_EBUFFER;
    }

    uint8_t *dst = out_frame->buffer;
    for (unsigned ch = 0; ch < channels; ch++) {
        encoder->state[ch].predictor = in_frame->buffer[ch];
        AVP_SET_LE16(dst, (uint16_t)encoder->state[ch].predictor);
        dst[2] = (uint8_t)encoder->state[ch].step_index;
        dst[3] = 0;
        dst += 4;
    }

    /* WAV IMA interleaves groups of four bytes per channel, low nibble first. */
    for (uint32_t i = 1; i < samples; i += 8) {
        for (unsigned ch = 0; ch < channels; ch++) {
            for (unsigned j = 0; j < 8; j += 2) {
                const int16_t *pcm = &in_frame->buffer[(i + j) * channels + ch];
                uint8_t lo = adpcm_ima_encode_nibble(&encoder->state[ch], pcm[0]);
                uint8_t hi = adpcm_ima_encode_nibble(&encoder->state[ch], pcm[channels]);
                *dst++ = (uint8_t)(lo | (hi << 4));
            }
        }
    }
    out_frame->packet_size = bytes;
    return AVP_OK;
}
