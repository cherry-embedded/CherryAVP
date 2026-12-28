/* SPDX-License-Identifier: Apache-2.0 */
#include "amr_codec.h"
#include "amrnb/interf_enc.h"

typedef struct {
    void *state;
    enum Mode mode;
} amr_pcm_encoder_t;

audio_codec_enc_handle_t amr_pcm_encode_open(const amr_enc_config_t *config)
{
    static const uint16_t rates[] = { 4750, 5150, 5900, 6700, 7400, 7950, 10200, 12200 };

    if (config == NULL) {
        return NULL;
    }

    unsigned mode = 0;
    while (mode < MRDTX && rates[mode] != config->bitrate) {
        mode++;
    }

    if (mode == MRDTX) {
        return NULL;
    }

    amr_pcm_encoder_t *encoder = avp_malloc(sizeof(*encoder));
    if (encoder != NULL) {
        encoder->mode = (enum Mode)mode;
        encoder->state = Encoder_Interface_init(config->dtx);
        if (!encoder->state) {
            avp_free(encoder);
            return NULL;
        }
    }
    return encoder;
}

void amr_pcm_encode_close(audio_codec_enc_handle_t handle)
{
    amr_pcm_encoder_t *encoder = handle;

    if (encoder != NULL) {
        Encoder_Interface_exit(encoder->state);
        avp_free(encoder);
    }
}

avp_status_t amr_pcm_encode_reset(audio_codec_enc_handle_t handle)
{
    amr_pcm_encoder_t *encoder = handle;

    if (encoder == NULL) {
        return AVP_EINVAL;
    }
    return Encoder_Interface_reset(encoder->state) ? AVP_EBADFRAME : AVP_OK;
}

avp_status_t amr_pcm_encode_frame(audio_codec_enc_handle_t handle,
                                  const audio_codec_enc_in_frame_t *in_frame,
                                  audio_codec_enc_out_frame_t *out_frame)
{
    static const uint8_t sizes[] = { 13, 14, 16, 18, 20, 21, 27, 32 };

    amr_pcm_encoder_t *encoder = handle;
    if (out_frame == NULL) {
        return AVP_EINVAL;
    }

    out_frame->packet_size = 0u;
    if (encoder == NULL || in_frame == NULL) {
        return encoder == NULL ? AVP_EINVAL : AVP_OK;
    }

    if (in_frame->buffer == NULL || out_frame->buffer == NULL ||
        in_frame->samples_per_channel != AMR_NB_SAMPLES) {
        return AVP_EINVAL;
    }

    if (out_frame->size < sizes[encoder->mode]) {
        return AVP_EBUFFER;
    }

    /* OpenCORE preprocesses samples in place and may write a trailing pad byte. */
    int16_t pcm[AMR_NB_SAMPLES];
    uint8_t packet[33];
    memcpy(pcm, in_frame->buffer, sizeof(pcm));
    int n = Encoder_Interface_Encode(encoder->state, encoder->mode, pcm, packet, 0);
    if (n <= 0 || n > sizes[encoder->mode]) {
        return AVP_EBADFRAME;
    }
    memcpy(out_frame->buffer, packet, n);
    out_frame->packet_size = n;
    return AVP_OK;
}
