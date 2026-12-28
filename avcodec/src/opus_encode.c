/* SPDX-License-Identifier: Apache-2.0 */
#include "opus_codec.h"
#include <opus.h>

audio_codec_enc_handle_t opus_pcm_encode_open(const opus_enc_config_t *config)
{
    static const int applications[] = { OPUS_APPLICATION_AUDIO, OPUS_APPLICATION_VOIP,
                                        OPUS_APPLICATION_RESTRICTED_LOWDELAY };
    int error;

    if (config == NULL || (unsigned)config->application >= sizeof(applications) / sizeof(applications[0]) ||
        config->complexity > 10 || config->packet_loss_percent > 100 ||
        config->bitrate > INT32_MAX || config->sample_rate > INT32_MAX) {
        return NULL;
    }
    OpusEncoder *encoder = opus_encoder_create((opus_int32)config->sample_rate, config->channels,
                                               applications[config->application], &error);
    if (encoder == NULL) {
        return NULL;
    }

    opus_int32 bitrate = (config->bitrate == 0) ? OPUS_AUTO : (opus_int32)config->bitrate;
    if (opus_encoder_ctl(encoder, OPUS_SET_BITRATE(bitrate)) != OPUS_OK ||
        opus_encoder_ctl(encoder, OPUS_SET_COMPLEXITY(config->complexity)) != OPUS_OK ||
        opus_encoder_ctl(encoder, OPUS_SET_VBR(config->enable_vbr)) != OPUS_OK ||
        opus_encoder_ctl(encoder, OPUS_SET_DTX(config->enable_dtx)) != OPUS_OK ||
        opus_encoder_ctl(encoder, OPUS_SET_INBAND_FEC(config->enable_fec)) != OPUS_OK ||
        opus_encoder_ctl(encoder, OPUS_SET_PACKET_LOSS_PERC(config->packet_loss_percent)) != OPUS_OK) {
        opus_encoder_destroy(encoder);
        return NULL;
    }
    return encoder;
}

void opus_pcm_encode_close(audio_codec_enc_handle_t handle)
{
    if (handle != NULL) {
        opus_encoder_destroy(handle);
    }
}

avp_status_t opus_pcm_encode_reset(audio_codec_enc_handle_t handle)
{
    if (handle == NULL) {
        return AVP_EINVAL;
    }
    int error = opus_encoder_ctl(handle, OPUS_RESET_STATE);
    return (error == OPUS_OK) ? AVP_OK : AVP_EBADFRAME;
}

static bool opus_pcm_frame_size_valid(uint32_t samples, uint32_t rate)
{
    /* One unit is 2.5 ms at every supported Opus sample rate. */
    const uint32_t unit = rate / 400u;
    return samples == unit || samples == 2u * unit || samples == 4u * unit ||
           samples == 8u * unit || samples == 16u * unit || samples == 24u * unit;
}

avp_status_t opus_pcm_encode_frame(audio_codec_enc_handle_t handle,
                                   const audio_codec_enc_in_frame_t *in_frame,
                                   audio_codec_enc_out_frame_t *out_frame)
{
    if (out_frame == NULL) {
        return AVP_EINVAL;
    }
    out_frame->packet_size = 0u;
    if (handle == NULL || in_frame == NULL) {
        return handle == NULL ? AVP_EINVAL : AVP_OK;
    }
    if (in_frame->buffer == NULL ||
        out_frame->buffer == NULL || in_frame->samples_per_channel == 0u ||
        in_frame->samples_per_channel > OPUS_CODEC_MAX_FRAME_SAMPLES || out_frame->size > INT32_MAX) {
        return AVP_EINVAL;
    }
    opus_int32 sample_rate;
    int error = opus_encoder_ctl(handle, OPUS_GET_SAMPLE_RATE(&sample_rate));
    if (error != OPUS_OK) {
        return AVP_EINVAL;
    }
    bool valid = opus_pcm_frame_size_valid(in_frame->samples_per_channel, (uint32_t)sample_rate);
    if (!valid) {
        return AVP_EINVAL;
    }
    if (out_frame->size == 0u) {
        return AVP_EBUFFER;
    }
    int bytes = opus_encode(handle, in_frame->buffer, (int)in_frame->samples_per_channel,
                            out_frame->buffer, (opus_int32)out_frame->size);
    if (bytes == OPUS_BUFFER_TOO_SMALL) {
        return AVP_EBUFFER;
    }
    if (bytes < 0) {
        return (bytes == OPUS_BAD_ARG) ? AVP_EINVAL : AVP_EBADFRAME;
    }
    out_frame->packet_size = (uint32_t)bytes;
    return AVP_OK;
}
