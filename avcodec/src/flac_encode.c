/* SPDX-License-Identifier: Apache-2.0 */
#include "flac_codec.h"
#include <FLAC/stream_encoder.h>

typedef struct {
    flac_enc_config_t config;
    FLAC__StreamEncoder *stream;
    uint8_t *pending;
    uint32_t capacity;
    uint32_t bytes;
    uint32_t retry_samples;
    bool retry;
    bool finished;
    avp_status_t error;
} flac_pcm_encoder_t;

/* libFLAC emits metadata during init and may write multiple frames per call. */
static FLAC__StreamEncoderWriteStatus flac_collect(const FLAC__StreamEncoder *stream,
                                                   const FLAC__byte data[], size_t bytes,
                                                   uint32_t samples, uint32_t frame,
                                                   void *user)
{
    flac_pcm_encoder_t *encoder = user;
    (void)stream;
    (void)samples;
    (void)frame;

    if (bytes > UINT32_MAX - encoder->bytes) {
        encoder->error = AVP_ERANGE;
        return FLAC__STREAM_ENCODER_WRITE_STATUS_FATAL_ERROR;
    }

    uint32_t total = encoder->bytes + (uint32_t)bytes;
    if (total > encoder->capacity) {
        uint32_t capacity = total;
        if (encoder->capacity <= UINT32_MAX / 2 && total < encoder->capacity * 2) {
            capacity = encoder->capacity * 2;
        }
        uint8_t *buf = avp_realloc(encoder->pending, capacity);
        if (!buf) {
            encoder->error = AVP_ENOMEM;
            return FLAC__STREAM_ENCODER_WRITE_STATUS_FATAL_ERROR;
        }
        encoder->pending = buf;
        encoder->capacity = capacity;
    }
    memcpy(encoder->pending + encoder->bytes, data, bytes);
    encoder->bytes = total;
    return FLAC__STREAM_ENCODER_WRITE_STATUS_OK;
}

avp_status_t flac_pcm_encode_reset(audio_codec_enc_handle_t handle)
{
    flac_pcm_encoder_t *encoder = handle;
    if (!encoder) {
        return AVP_EINVAL;
    }

    if (encoder->stream) {
        FLAC__stream_encoder_delete(encoder->stream);
    }

    encoder->bytes = 0;
    encoder->retry = false;
    encoder->finished = false;
    encoder->error = AVP_OK;

    FLAC__StreamEncoder *stream = FLAC__stream_encoder_new();
    encoder->stream = stream;
    if (!stream) {
        encoder->error = AVP_ENOMEM;
        return encoder->error;
    }

    const flac_enc_config_t *cfg = &encoder->config;
    if (!FLAC__stream_encoder_set_channels(stream, cfg->channels) ||
        !FLAC__stream_encoder_set_bits_per_sample(stream, 16) ||
        !FLAC__stream_encoder_set_sample_rate(stream, cfg->sample_rate) ||
        !FLAC__stream_encoder_set_compression_level(stream, cfg->compression_level) ||
        !FLAC__stream_encoder_set_blocksize(stream, cfg->block_size) ||
        FLAC__stream_encoder_init_stream(stream, flac_collect, NULL, NULL, NULL, encoder) !=
            FLAC__STREAM_ENCODER_INIT_STATUS_OK) {
        if (encoder->error == AVP_OK) {
            encoder->error = AVP_EINVAL;
        }
    }
    return encoder->error;
}

audio_codec_enc_handle_t flac_pcm_encode_open(const flac_enc_config_t *config)
{
    if (!config || !config->sample_rate || !config->channels ||
        config->channels > FLAC__MAX_CHANNELS || config->compression_level > 8) {
        return NULL;
    }

    flac_pcm_encoder_t *encoder = avp_calloc(1, sizeof(*encoder));
    if (encoder) {
        encoder->config = *config;
        if (flac_pcm_encode_reset(encoder) != AVP_OK) {
            if (encoder->stream) {
                FLAC__stream_encoder_delete(encoder->stream);
            }
            avp_free(encoder->pending);
            avp_free(encoder);
            return NULL;
        }
    }
    return encoder;
}

void flac_pcm_encode_close(audio_codec_enc_handle_t handle)
{
    flac_pcm_encoder_t *encoder = handle;

    if (encoder) {
        if (encoder->stream) {
            FLAC__stream_encoder_delete(encoder->stream);
        }
        avp_free(encoder->pending);
        avp_free(encoder);
    }
}

static bool flac_submit(flac_pcm_encoder_t *encoder, const int16_t *pcm, uint32_t samples)
{
    FLAC__int32 buffer[128];
    unsigned channels = encoder->config.channels;

    while (samples) {
        unsigned count = MIN(samples, 128u / channels);
        for (unsigned i = 0; i < count * channels; i++) {
            buffer[i] = *pcm++;
        }
        if (!FLAC__stream_encoder_process_interleaved(encoder->stream, buffer, count)) {
            return false;
        }
        samples -= count;
    }
    return true;
}

avp_status_t flac_pcm_encode_frame(audio_codec_enc_handle_t handle,
                                   const audio_codec_enc_in_frame_t *in_frame,
                                   audio_codec_enc_out_frame_t *out_frame)
{
    flac_pcm_encoder_t *encoder = handle;

    if (!out_frame) {
        return AVP_EINVAL;
    }

    out_frame->packet_size = 0;
    if (!encoder || !out_frame->buffer ||
        (in_frame && (!in_frame->buffer || !in_frame->samples_per_channel || encoder->finished))) {
        return AVP_EINVAL;
    }

    if (encoder->error != AVP_OK) {
        return encoder->error;
    }

    uint32_t samples = in_frame ? in_frame->samples_per_channel : 0;
    if (encoder->retry) {
        /* The library has consumed this input. Only retry copying its output. */
        if (samples != encoder->retry_samples) {
            return AVP_EINVAL;
        }
    } else if (!encoder->finished) {
        bool ok;
        if (in_frame) {
            ok = flac_submit(encoder, in_frame->buffer, samples);
        } else {
            ok = FLAC__stream_encoder_finish(encoder->stream);
            encoder->finished = true;
        }
        if (!ok) {
            if (encoder->error == AVP_OK) {
                encoder->error = AVP_EBADFRAME;
            }
            return encoder->error;
        }
    }
    if (encoder->bytes > out_frame->size) {
        encoder->retry = true;
        encoder->retry_samples = samples;
        return AVP_EBUFFER;
    }
    if (encoder->bytes) {
        memcpy(out_frame->buffer, encoder->pending, encoder->bytes);
        out_frame->packet_size = encoder->bytes;
        encoder->bytes = 0;
    }
    encoder->retry = false;
    return AVP_OK;
}
