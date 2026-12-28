/*
 * Copyright (c) 2026, sakumisu
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#ifndef ALAC_CODEC_H
#define ALAC_CODEC_H

#include "audio_codec_common.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ALAC_MAGIC_COOKIE_MAX_SIZE 48u

typedef struct {
    uint8_t magic_cookie[ALAC_MAGIC_COOKIE_MAX_SIZE];
    uint32_t magic_cookie_size;
} alac_dec_config_t;

/**
 * \brief Open and initialize the context.
 * \param config Parameter config.
 * \return Decoder handle value.
 */
audio_codec_dec_handle_t alac_pcm_decode_open(const alac_dec_config_t *config);
/**
 * \brief Close the context and release resources.
 * \param handle Parameter handle.
 */
void alac_pcm_decode_close(audio_codec_dec_handle_t handle);

/**
 * \brief Clear decoder history while retaining the stream configuration.
 * \param handle Decoder handle.
 * \return Status code. See avp_status_t for details.
 */
avp_status_t alac_pcm_decode_reset(audio_codec_dec_handle_t handle);

/**
 * \brief Decode one input frame into PCM output.
 * \param handle Parameter handle.
 * \param in_frame Parameter in_frame.
 * \param out_frame Parameter out_frame.
 * \return Status code. See avp_status_t for details.
 */
avp_status_t alac_pcm_decode_frame(audio_codec_dec_handle_t handle,
                                   audio_codec_dec_in_frame_t *in_frame,
                                   audio_codec_dec_out_frame_t *out_frame);

typedef struct {
    uint32_t sample_rate;
    uint8_t channels; /*!< 1 or 2 */
    alac_dec_config_t *decoder_config; /*!< Optional cookie destination written during open */
} alac_enc_config_t;

/**
 * \brief Open and initialize the encoder.
 * \param config PCM format and encoder settings.
 * \return Encoder handle or NULL on failure.
 */
audio_codec_enc_handle_t alac_pcm_encode_open(const alac_enc_config_t *config);

/**
 * \brief Close the encoder and release resources.
 * \param handle Encoder handle.
 */
void alac_pcm_encode_close(audio_codec_enc_handle_t handle);

/**
 * \brief Clear encoder history while retaining the stream configuration.
 * \param handle Encoder handle.
 * \return Status code. See avp_status_t for details.
 */
avp_status_t alac_pcm_encode_reset(audio_codec_enc_handle_t handle);

/**
 * \brief Encode 1 to 4096 samples per channel into one raw ALAC packet.
 * Reserve the PCM byte count plus 8 bytes for the output buffer.
 * \param handle Encoder handle.
 * \param in_frame Interleaved PCM16 and sample count per channel, or NULL to drain.
 * \param out_frame Output buffer and capacity. packet_size receives the number of bytes written.
 * \return Status code. See avp_status_t for details.
 */
avp_status_t alac_pcm_encode_frame(audio_codec_enc_handle_t handle,
                                   const audio_codec_enc_in_frame_t *in_frame,
                                   audio_codec_enc_out_frame_t *out_frame);

#ifdef __cplusplus
}
#endif

#endif
