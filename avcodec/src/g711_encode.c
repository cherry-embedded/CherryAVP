/* SPDX-License-Identifier: Apache-2.0 */
#include "g711_codec.h"

static uint8_t g711_compand(int16_t sample, g711_format_t format)
{
    uint32_t magnitude = sample < 0 ? (uint32_t)(-1 - sample) : (uint32_t)sample;
    uint8_t mask = sample < 0 ? 0x7fu : 0xffu;
    uint32_t segment = 0u;

    if (format == G711_FORMAT_MULAW) {
        /* Convert to signed 14-bit PCM before taking the magnitude. */
        int32_t linear = sample >> 2;
        magnitude = (uint32_t)(linear < 0 ? -linear : linear) * 4u + 0x84u;
        if (magnitude > 32767u) {
            magnitude = 32767u;
        }
    } else {
        mask ^= 0x2au;
    }
    for (uint32_t high = magnitude >> 8; high; high >>= 1) {
        segment++;
    }
    uint32_t shift = segment + 3u;
    if (format == G711_FORMAT_ALAW && segment == 0u) {
        shift = 4u;
    }
    return (uint8_t)(mask ^ (segment << 4) ^ ((magnitude >> shift) & 15u));
}

audio_codec_enc_handle_t g711_pcm_encode_open(const g711_enc_config_t *config)
{
    if (config == NULL || !config->channels || !config->sample_rate ||
        (config->format != G711_FORMAT_ALAW && config->format != G711_FORMAT_MULAW)) {
        return NULL;
    }
    g711_enc_config_t *encoder = avp_malloc(sizeof(*encoder));
    if (encoder != NULL) {
        *encoder = *config;
    }
    return encoder;
}

void g711_pcm_encode_close(audio_codec_enc_handle_t handle)
{
    avp_free(handle);
}

avp_status_t g711_pcm_encode_reset(audio_codec_enc_handle_t handle)
{
    return handle == NULL ? AVP_EINVAL : AVP_OK;
}

avp_status_t g711_pcm_encode_frame(audio_codec_enc_handle_t handle,
                                   const audio_codec_enc_in_frame_t *in_frame,
                                   audio_codec_enc_out_frame_t *out_frame)
{
    const g711_enc_config_t *config = handle;

    if (out_frame == NULL) {
        return AVP_EINVAL;
    }

    out_frame->packet_size = 0u;
    if (config == NULL || in_frame == NULL) {
        return config == NULL ? AVP_EINVAL : AVP_OK;
    }

    if (!in_frame->buffer || !out_frame->buffer || !in_frame->samples_per_channel ||
        in_frame->samples_per_channel > UINT32_MAX / config->channels) {
        return AVP_EINVAL;
    }

    uint32_t count = in_frame->samples_per_channel * config->channels;
    if (count > out_frame->size) {
        return AVP_EBUFFER;
    }

    for (uint32_t i = 0; i < count; i++) {
        out_frame->buffer[i] = g711_compand(in_frame->buffer[i], config->format);
    }
    out_frame->packet_size = count;
    return AVP_OK;
}
