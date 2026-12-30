/* SPDX-License-Identifier: Apache-2.0 */
#include "alac_codec.h"
#include "ALACEncoder.h"
#include "ALACBitUtilities.h"
#include <new>

typedef struct {
    ALACEncoder *codec;
    AudioFormatDescription input;
    AudioFormatDescription output;
    uint8_t *packet;
} alac_pcm_encoder_t;

audio_codec_enc_handle_t alac_pcm_encode_open(const alac_enc_config_t *config)
{
    if (config == NULL || !config->sample_rate || (config->channels != 1 && config->channels != 2)) {
        return NULL;
    }

    alac_pcm_encoder_t *encoder = (alac_pcm_encoder_t *)avp_calloc(1, sizeof(*encoder));
    if (encoder == NULL) {
        return NULL;
    }

    encoder->input.mChannelsPerFrame = config->channels;
    encoder->input.mBytesPerPacket = sizeof(int16_t) * config->channels;
    encoder->output.mChannelsPerFrame = config->channels;
    encoder->output.mSampleRate = config->sample_rate;
    encoder->output.mFormatFlags = 1; /* 16-bit ALAC */
    /* Apple writes speculative compressed data before deciding to use an escape frame. */
    encoder->packet = (uint8_t *)avp_malloc(kALACDefaultFrameSize * config->channels * 5u + 1u);

    if (!encoder->packet || alac_pcm_encode_reset(encoder) != AVP_OK) {
        avp_free(encoder->packet);
        avp_free(encoder);
        return NULL;
    }

    if (config->decoder_config) {
        alac_dec_config_t *dec = config->decoder_config;
        dec->magic_cookie_size = sizeof(dec->magic_cookie);
        encoder->codec->GetMagicCookie(dec->magic_cookie, &dec->magic_cookie_size);
    }
    return encoder;
}

void alac_pcm_encode_close(audio_codec_enc_handle_t handle)
{
    alac_pcm_encoder_t *encoder = (alac_pcm_encoder_t *)handle;

    if (encoder != NULL) {
        delete encoder->codec;
        avp_free(encoder->packet);
        avp_free(encoder);
    }
}

avp_status_t alac_pcm_encode_reset(audio_codec_enc_handle_t handle)
{
    alac_pcm_encoder_t *encoder = (alac_pcm_encoder_t *)handle;
    if (encoder == NULL) {
        return AVP_EINVAL;
    }

    ALACEncoder *codec = new (std::nothrow) ALACEncoder();
    if (!codec || codec->InitializeEncoder(encoder->output)) {
        delete codec;
        return AVP_ENOMEM;
    }

    delete encoder->codec;
    encoder->codec = codec;
    return AVP_OK;
}

avp_status_t alac_pcm_encode_frame(audio_codec_enc_handle_t handle,
                                   const audio_codec_enc_in_frame_t *in_frame,
                                   audio_codec_enc_out_frame_t *out_frame)
{
    alac_pcm_encoder_t *encoder = (alac_pcm_encoder_t *)handle;

    if (out_frame == NULL) {
        return AVP_EINVAL;
    }

    out_frame->packet_size = 0u;
    if (encoder == NULL || in_frame == NULL) {
        return encoder == NULL ? AVP_EINVAL : AVP_OK;
    }

    uint32_t samples = in_frame->samples_per_channel;
    if (in_frame->buffer == NULL || out_frame->buffer == NULL || !samples || samples > kALACDefaultFrameSize) {
        return AVP_EINVAL;
    }

    int32_t bytes = samples * encoder->input.mBytesPerPacket;
    if (out_frame->size < (uint32_t)bytes + 8u) {
        return AVP_EBUFFER;
    }

    if (samples < 256) {
        /* Short tails cannot supply the predictor search with 8 samples at 32:1. */
        BitBuffer bits;
        BitBufferInit(&bits, encoder->packet, bytes + 8);
        BitBufferWrite(&bits, encoder->input.mChannelsPerFrame == 1 ? ID_SCE : ID_CPE, 3);
        BitBufferWrite(&bits, 0, 16);
        BitBufferWrite(&bits, 9, 4); /* partial, uncompressed */
        BitBufferWrite(&bits, samples, 32);
        for (uint32_t i = 0; i < samples * encoder->input.mChannelsPerFrame; i++) {
            BitBufferWrite(&bits, (uint16_t)in_frame->buffer[i], 16);
        }
        BitBufferWrite(&bits, ID_END, 3);
        BitBufferByteAlign(&bits, 1);
        bytes = BitBufferGetPosition(&bits) / 8;
    } else if (encoder->codec->Encode(encoder->input, encoder->output,
                                      (uint8_t *)in_frame->buffer, encoder->packet, &bytes)) {
        return AVP_EBADFRAME;
    }

    if (bytes <= 0 || (uint32_t)bytes > out_frame->size) {
        return AVP_EBADFRAME;
    }
    memcpy(out_frame->buffer, encoder->packet, bytes);
    out_frame->packet_size = bytes;
    return AVP_OK;
}
