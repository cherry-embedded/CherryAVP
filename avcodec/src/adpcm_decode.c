/*
 * Copyright (c) 2026, sakumisu
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include "adpcm_common.h"

typedef struct {
    adpcm_dec_config_t config;
    uint32_t samples_per_block;
} adpcm_pcm_decoder_t;

static int16_t adpcm_ima_clip_int16(int32_t sample)
{
    if (sample > 32767) {
        return 32767;
    }

    if (sample < -32768) {
        return -32768;
    }

    return (int16_t)sample;
}

audio_codec_dec_handle_t adpcm_pcm_decode_open(const adpcm_dec_config_t *config)
{
    adpcm_pcm_decoder_t *decoder;
    uint32_t samples_per_block;

    if (config == NULL ||
        config->channels == 0u ||
        config->channels > ADPCM_IMA_MAX_CHANNELS ||
        config->block_align == 0u ||
        config->sample_rate == 0u) {
        return NULL;
    }

    samples_per_block = adpcm_ima_samples_per_block(config->block_align,
                                                    config->channels);
    if (samples_per_block == 0u) {
        return NULL;
    }

    decoder = (adpcm_pcm_decoder_t *)avp_malloc(sizeof(*decoder));
    if (decoder == NULL) {
        return NULL;
    }

    decoder->config = *config;
    decoder->samples_per_block = samples_per_block;
    return (audio_codec_dec_handle_t)decoder;
}

void adpcm_pcm_decode_close(audio_codec_dec_handle_t handle)
{
    avp_free(handle);
}

avp_status_t adpcm_pcm_decode_reset(audio_codec_dec_handle_t handle)
{
    return handle == NULL ? AVP_EINVAL : AVP_OK;
}

avp_status_t adpcm_pcm_decode_frame(audio_codec_dec_handle_t handle,
                                    audio_codec_dec_in_frame_t *in_frame,
                                    audio_codec_dec_out_frame_t *out_frame)
{
    adpcm_pcm_decoder_t *decoder = (adpcm_pcm_decoder_t *)handle;
    adpcm_ima_channel_state_t state[ADPCM_IMA_MAX_CHANNELS];
    uint32_t channel_samples[ADPCM_IMA_MAX_CHANNELS];
    const adpcm_dec_config_t *config;
    uint32_t samples_per_block;
    uint32_t header_size;
    uint32_t offset;
    uint32_t ch;

    if (decoder == NULL ||
        in_frame == NULL || out_frame == NULL ||
        in_frame->buffer == NULL || out_frame->buffer == NULL) {
        return AVP_EINVAL;
    }

    config = &decoder->config;
    samples_per_block = decoder->samples_per_block;

    out_frame->require_size = 0u;
    out_frame->pcm_size = 0u;
    in_frame->consumed_size = 0u;

    header_size = config->channels * 4u;

    if (config->block_align > in_frame->size || header_size > in_frame->size) {
        return AVP_ELACKFRAME;
    }

    out_frame->require_size = samples_per_block * config->channels * (uint32_t)sizeof(int16_t);
    if (out_frame->size < out_frame->require_size) {
        return AVP_EBUFFER;
    }

    for (ch = 0u; ch < config->channels; ch++) {
        const uint8_t *channel_header = in_frame->buffer + ch * 4u;

        state[ch].predictor = (int16_t)AVP_GET_LE16(channel_header);
        state[ch].step_index = channel_header[2];
        if (state[ch].step_index > 88) {
            return AVP_EBADFRAME;
        }

        out_frame->buffer[ch] = adpcm_ima_clip_int16(state[ch].predictor);
        channel_samples[ch] = 1u;
    }

    offset = header_size;

    while (offset < config->block_align) {
        uint32_t done_channels = 0u;

        for (ch = 0u; ch < config->channels; ch++) {
            if (channel_samples[ch] >= samples_per_block) {
                done_channels++;
            }
        }
        if (done_channels == config->channels) {
            break;
        }

        for (ch = 0u; ch < config->channels && offset < config->block_align; ch++) {
            uint32_t byte_count;

            for (byte_count = 0u;
                 byte_count < 4u && offset < config->block_align && channel_samples[ch] < samples_per_block;
                 byte_count++) {
                uint8_t code = in_frame->buffer[offset++];
                uint32_t sample_index = channel_samples[ch];

                out_frame->buffer[(sample_index * config->channels) + ch] =
                    adpcm_ima_decode_nibble(&state[ch], code & 0x0fu);
                sample_index++;
                if (sample_index < samples_per_block) {
                    out_frame->buffer[(sample_index * config->channels) + ch] =
                        adpcm_ima_decode_nibble(&state[ch], code >> 4);
                    sample_index++;
                }
                channel_samples[ch] = sample_index;
            }
        }
    }

    for (ch = 0u; ch < config->channels; ch++) {
        if (channel_samples[ch] != samples_per_block) {
            return AVP_EBADFRAME;
        }
    }

    out_frame->sample_rate = config->sample_rate;
    out_frame->bitrate = audio_codec_calc_bitrate_kbps(config->block_align,
                                                       config->sample_rate,
                                                       samples_per_block);
    out_frame->samples_per_channel = samples_per_block;
    out_frame->duration_ms = audio_codec_calc_duration_ms(samples_per_block,
                                                          config->sample_rate);
    out_frame->channels = (uint8_t)config->channels;
    out_frame->bits_per_sample = 16u;
    out_frame->pcm_size = samples_per_block * config->channels * (uint32_t)sizeof(int16_t);

    in_frame->consumed_size = config->block_align;

    return AVP_OK;
}
