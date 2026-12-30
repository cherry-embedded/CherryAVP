/* SPDX-License-Identifier: Apache-2.0 */
#include "audio_codec.h"

typedef struct {
    void (*close)(audio_codec_enc_handle_t);
    avp_status_t (*reset)(audio_codec_enc_handle_t);
    avp_status_t (*frame)(audio_codec_enc_handle_t, const audio_codec_enc_in_frame_t *,
                          audio_codec_enc_out_frame_t *);
} audio_codec_enc_driver_t;

typedef struct {
    const audio_codec_enc_driver_t *driver;
    audio_codec_enc_handle_t encoder;
} audio_codec_enc_context_t;

audio_codec_enc_handle_t audio_codec_enc_open(const audio_codec_enc_config_t *config)
{
    const audio_codec_enc_driver_t *driver;
    audio_codec_enc_handle_t encoder;
    audio_codec_enc_context_t *ctx;

    if (config == NULL) {
        return NULL;
    }
    ctx = avp_malloc(sizeof(*ctx));
    if (ctx == NULL) {
        return NULL;
    }

    switch (config->codec_type) {
#ifdef CONFIG_CHERRYAVP_G711
        case AUDIO_CODEC_ID_G711_ALAW:
        case AUDIO_CODEC_ID_G711_ULAW: {
            static const audio_codec_enc_driver_t g711 = {
                g711_pcm_encode_close, g711_pcm_encode_reset, g711_pcm_encode_frame
            };
            g711_enc_config_t cfg = config->g711_config;
            cfg.format = config->codec_type == AUDIO_CODEC_ID_G711_ALAW ? G711_FORMAT_ALAW : G711_FORMAT_MULAW;
            driver = &g711;
            encoder = g711_pcm_encode_open(&cfg);
            break;
        }
#endif
#ifdef CONFIG_CHERRYAVP_G722
        case AUDIO_CODEC_ID_G722: {
            static const audio_codec_enc_driver_t g722 = {
                g722_pcm_encode_close, g722_pcm_encode_reset, g722_pcm_encode_frame
            };
            driver = &g722;
            encoder = g722_pcm_encode_open(&config->g722_config);
            break;
        }
#endif
#ifdef CONFIG_CHERRYAVP_ADPCM
        case AUDIO_CODEC_ID_IMA_ADPCM: {
            static const audio_codec_enc_driver_t adpcm = {
                adpcm_pcm_encode_close, adpcm_pcm_encode_reset, adpcm_pcm_encode_frame
            };
            driver = &adpcm;
            encoder = adpcm_pcm_encode_open(&config->adpcm_config);
            break;
        }
#endif
#ifdef CONFIG_CHERRYAVP_FLAC
        case AUDIO_CODEC_ID_FLAC: {
            static const audio_codec_enc_driver_t flac = {
                flac_pcm_encode_close, flac_pcm_encode_reset, flac_pcm_encode_frame
            };
            driver = &flac;
            encoder = flac_pcm_encode_open(&config->flac_config);
            break;
        }
#endif
#ifdef CONFIG_CHERRYAVP_OPUS
        case AUDIO_CODEC_ID_OPUS: {
            static const audio_codec_enc_driver_t opus = {
                opus_pcm_encode_close, opus_pcm_encode_reset, opus_pcm_encode_frame
            };
            driver = &opus;
            encoder = opus_pcm_encode_open(&config->opus_config);
            break;
        }
#endif
#ifdef CONFIG_CHERRYAVP_AMR
        case AUDIO_CODEC_ID_AMR: {
            static const audio_codec_enc_driver_t amr = {
                amr_pcm_encode_close, amr_pcm_encode_reset, amr_pcm_encode_frame
            };
            driver = &amr;
            encoder = amr_pcm_encode_open(&config->amr_config);
            break;
        }
#endif
#ifdef CONFIG_CHERRYAVP_ALAC
        case AUDIO_CODEC_ID_ALAC: {
            static const audio_codec_enc_driver_t alac = {
                alac_pcm_encode_close, alac_pcm_encode_reset, alac_pcm_encode_frame
            };
            driver = &alac;
            encoder = alac_pcm_encode_open(&config->alac_config);
            break;
        }
#endif
#ifdef CONFIG_CHERRYAVP_VORBIS
        case AUDIO_CODEC_ID_VORBIS: {
            static const audio_codec_enc_driver_t vorbis = {
                vorbis_pcm_encode_close, vorbis_pcm_encode_reset, vorbis_pcm_encode_frame
            };
            driver = &vorbis;
            encoder = vorbis_pcm_encode_open(&config->vorbis_config);
            break;
        }
#endif
        default:
            avp_free(ctx);
            return NULL;
    }
    if (encoder == NULL) {
        avp_free(ctx);
        return NULL;
    }
    ctx->driver = driver;
    ctx->encoder = encoder;
    return ctx;
}

void audio_codec_enc_close(audio_codec_enc_handle_t handle)
{
    audio_codec_enc_context_t *ctx = handle;

    if (ctx != NULL) {
        ctx->driver->close(ctx->encoder);
        avp_free(ctx);
    }
}

avp_status_t audio_codec_enc_reset(audio_codec_enc_handle_t handle)
{
    audio_codec_enc_context_t *ctx = handle;
    return ctx == NULL ? AVP_EINVAL : ctx->driver->reset(ctx->encoder);
}

avp_status_t audio_codec_enc_frame(audio_codec_enc_handle_t handle,
                                   const audio_codec_enc_in_frame_t *in_frame,
                                   audio_codec_enc_out_frame_t *out_frame)
{
    audio_codec_enc_context_t *ctx = handle;

    if (handle == NULL || out_frame == NULL) {
        return AVP_EINVAL;
    }

    out_frame->packet_size = 0u;
    return ctx->driver->frame(ctx->encoder, in_frame, out_frame);
}
