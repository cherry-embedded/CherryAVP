/* SPDX-License-Identifier: Apache-2.0 */
#include "vorbis_codec.h"
#include <vorbis/vorbisenc.h>

typedef struct {
    vorbis_enc_config_t config;
    vorbis_info info;
    vorbis_comment comment;
    vorbis_dsp_state dsp;
    vorbis_block block;
    ogg_stream_state stream;
    avp_packet_t pending;
    uint32_t retry_samples;
    bool retry;
    bool finished;
    avp_status_t status;
} vorbis_pcm_encoder_t;

static avp_status_t vorbis_collect_pages(vorbis_pcm_encoder_t *encoder, bool flush)
{
    ogg_page page;
    avp_packet_t *pending = &encoder->pending;
    while (flush ? ogg_stream_flush(&encoder->stream, &page) : ogg_stream_pageout(&encoder->stream, &page)) {
        uint32_t bytes = page.header_len + page.body_len;
        avp_status_t status = avp_packet_expand(pending, pending->size + bytes);
        if (status != AVP_OK) {
            return status;
        }
        memcpy(pending->buf + pending->size, page.header, page.header_len);
        memcpy(pending->buf + pending->size + page.header_len, page.body, page.body_len);
        pending->size += bytes;
    }
    return AVP_OK;
}

static avp_status_t vorbis_start(vorbis_pcm_encoder_t *encoder)
{
    ogg_packet id, comment, setup;
    vorbis_info_init(&encoder->info);
    vorbis_comment_init(&encoder->comment);
    if (vorbis_encode_init_vbr(&encoder->info, encoder->config.channels,
                               encoder->config.sample_rate, encoder->config.quality)) {
        return AVP_EUNSUPPORTED;
    }
    if (vorbis_analysis_init(&encoder->dsp, &encoder->info) ||
        vorbis_block_init(&encoder->dsp, &encoder->block) ||
        ogg_stream_init(&encoder->stream, encoder->config.serial) ||
        vorbis_analysis_headerout(&encoder->dsp, &encoder->comment, &id, &comment, &setup) ||
        ogg_stream_packetin(&encoder->stream, &id) ||
        ogg_stream_packetin(&encoder->stream, &comment) ||
        ogg_stream_packetin(&encoder->stream, &setup)) {
        return AVP_EBADHEADER;
    }
    return vorbis_collect_pages(encoder, true);
}

static void vorbis_clear_encoder(vorbis_pcm_encoder_t *encoder)
{
    ogg_stream_clear(&encoder->stream);
    vorbis_block_clear(&encoder->block);
    vorbis_dsp_clear(&encoder->dsp);
    vorbis_comment_clear(&encoder->comment);
    vorbis_info_clear(&encoder->info);
    avp_free(encoder->pending.buf);
}

audio_codec_enc_handle_t vorbis_pcm_encode_open(const vorbis_enc_config_t *config)
{
    if (config == NULL || (config->channels != 1 && config->channels != 2) ||
        config->sample_rate < 8000 || config->sample_rate > 192000 ||
        !(config->quality >= -0.1f && config->quality <= 1.0f)) {
        return NULL;
    }
    vorbis_pcm_encoder_t *encoder = avp_calloc(1, sizeof(*encoder));
    if (encoder != NULL) {
        encoder->config = *config;
        if (vorbis_start(encoder) != AVP_OK) {
            vorbis_clear_encoder(encoder);
            avp_free(encoder);
            return NULL;
        }
    }
    return encoder;
}

void vorbis_pcm_encode_close(audio_codec_enc_handle_t handle)
{
    vorbis_pcm_encoder_t *encoder = handle;
    if (encoder != NULL) {
        vorbis_clear_encoder(encoder);
        avp_free(encoder);
    }
}

avp_status_t vorbis_pcm_encode_reset(audio_codec_enc_handle_t handle)
{
    vorbis_pcm_encoder_t *encoder = handle;
    if (encoder == NULL) {
        return AVP_EINVAL;
    }
    vorbis_enc_config_t config = encoder->config;
    vorbis_clear_encoder(encoder);
    memset(encoder, 0, sizeof(*encoder));
    encoder->config = config;
    encoder->status = vorbis_start(encoder);
    return encoder->status;
}

static avp_status_t vorbis_submit(vorbis_pcm_encoder_t *encoder, const audio_codec_enc_in_frame_t *in_frame)
{
    if (in_frame) {
        float **pcm = vorbis_analysis_buffer(&encoder->dsp, in_frame->samples_per_channel);
        if (!pcm) {
            return AVP_ENOMEM;
        }
        const int16_t *src = in_frame->buffer;
        for (uint32_t i = 0; i < in_frame->samples_per_channel; i++) {
            for (unsigned ch = 0; ch < encoder->config.channels; ch++) {
                pcm[ch][i] = *src++ / 32768.0f;
            }
        }
    }
    if (vorbis_analysis_wrote(&encoder->dsp, in_frame ? in_frame->samples_per_channel : 0)) {
        return AVP_EBADFRAME;
    }
    int result;
    while ((result = vorbis_analysis_blockout(&encoder->dsp, &encoder->block)) == 1) {
        ogg_packet packet;
        if (vorbis_analysis(&encoder->block, &packet) || ogg_stream_packetin(&encoder->stream, &packet)) {
            return AVP_EBADFRAME;
        }
    }
    return result < 0 ? AVP_EBADFRAME : vorbis_collect_pages(encoder, !in_frame);
}

avp_status_t vorbis_pcm_encode_frame(audio_codec_enc_handle_t handle,
                                     const audio_codec_enc_in_frame_t *in_frame,
                                     audio_codec_enc_out_frame_t *out_frame)
{
    vorbis_pcm_encoder_t *encoder = handle;
    if (out_frame == NULL) {
        return AVP_EINVAL;
    }
    out_frame->packet_size = 0u;
    if (encoder == NULL || out_frame->buffer == NULL ||
        (in_frame && (!in_frame->buffer || !in_frame->samples_per_channel ||
                      in_frame->samples_per_channel > 65536u || encoder->finished))) {
        return AVP_EINVAL;
    }
    if (encoder->status != AVP_OK) {
        return encoder->status;
    }
    uint32_t samples = in_frame ? in_frame->samples_per_channel : 0;
    if (encoder->retry) {
        if (samples != encoder->retry_samples) {
            return AVP_EINVAL;
        }
    } else if (!encoder->finished) {
        encoder->status = vorbis_submit(encoder, in_frame);
        if (encoder->status != AVP_OK) {
            return encoder->status;
        }
        encoder->finished = !in_frame;
    }
    if (encoder->pending.size > out_frame->size) {
        encoder->retry = true;
        encoder->retry_samples = samples;
        return AVP_EBUFFER;
    }
    if (encoder->pending.size) {
        memcpy(out_frame->buffer, encoder->pending.buf, encoder->pending.size);
        out_frame->packet_size = encoder->pending.size;
        encoder->pending.size = 0;
    }
    encoder->retry = false;
    return AVP_OK;
}
