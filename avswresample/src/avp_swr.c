/*
 * Copyright (c) 2026, sakumisu
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include "avp_swr.h"
#include <speex/speex_resampler.h>

static inline int avp_swr_check_sample_params(uint8_t channels, uint16_t bits_per_sample)
{
    return channels != 0u &&
           avp_swr_get_sample_bytes(bits_per_sample) != 0u;
}

static inline int avp_swr_check_planar_buffer(avp_sw_sample_t data[], uint8_t channels)
{
    uint8_t ch;

    if (data == NULL || channels == 0u) {
        return 0;
    }

    for (ch = 0u; ch < channels; ch++) {
        if (data[ch] == NULL) {
            return 0;
        }
    }

    return 1;
}

static inline int32_t avp_clip_s32(int64_t sample)
{
    if (sample > INT32_MAX) {
        return INT32_MAX;
    }
    if (sample < INT32_MIN) {
        return INT32_MIN;
    }
    return (int32_t)sample;
}

static inline int16_t avp_clip_s16(int32_t sample)
{
    if (sample > INT16_MAX) {
        return INT16_MAX;
    }
    if (sample < INT16_MIN) {
        return INT16_MIN;
    }
    return (int16_t)sample;
}

static inline uint8_t avp_clip_u8(int32_t sample)
{
    if (sample > UINT8_MAX) {
        return UINT8_MAX;
    }
    if (sample < 0) {
        return 0u;
    }
    return (uint8_t)sample;
}

static inline const uint8_t *avp_swr_get_interleaved_sample_ptr(avp_sw_sample_t data,
                                                                uint32_t sample_idx,
                                                                uint8_t ch,
                                                                uint8_t channels,
                                                                uint16_t bits_per_sample)
{
    uint8_t bytes = avp_swr_get_sample_bytes(bits_per_sample);

    return (const uint8_t *)data + ((size_t)sample_idx * channels + ch) * bytes;
}

static inline const uint8_t *avp_swr_get_planar_sample_ptr(avp_sw_sample_t data[],
                                                           uint32_t sample_idx,
                                                           uint8_t ch,
                                                           uint16_t bits_per_sample)
{
    uint8_t bytes = avp_swr_get_sample_bytes(bits_per_sample);

    return (const uint8_t *)data[ch] + (size_t)sample_idx * bytes;
}

static inline int32_t avp_swr_read_sample(const uint8_t *sample,
                                          uint16_t bits_per_sample)
{
    switch (bits_per_sample) {
        case 8u:
            return ((int32_t)sample[0] - 128) * 16777216;
        case 16u: {
            int16_t value;

            memcpy(&value, sample, sizeof(value));
            return (int32_t)value * 65536;
        }
        case 24u: {
            int32_t value;

            value = (int32_t)((uint32_t)sample[0] |
                              ((uint32_t)sample[1] << 8) |
                              ((uint32_t)sample[2] << 16));
            if ((value & 0x00800000) != 0) {
                value |= (int32_t)0xff000000;
            }
            return (int32_t)((int64_t)value * 256LL);
        }
        case 32u: {
            int32_t value;

            memcpy(&value, sample, sizeof(value));
            return value;
        }
        default:
            return 0;
    }
}

static inline void avp_swr_write_sample(uint8_t *dst,
                                        uint16_t bits_per_sample,
                                        int32_t sample)
{
    switch (bits_per_sample) {
        case 8u: {
            int32_t value = (int32_t)(((int64_t)sample + 2147483648LL) / 16777216LL);

            dst[0] = avp_clip_u8(value);
            break;
        }
        case 16u: {
            int16_t value = avp_clip_s16(sample / 65536);

            memcpy(dst, &value, sizeof(value));
            break;
        }
        case 24u: {
            uint32_t value = (uint32_t)(sample / 256);

            dst[0] = (uint8_t)(value & 0xffu);
            dst[1] = (uint8_t)((value >> 8) & 0xffu);
            dst[2] = (uint8_t)((value >> 16) & 0xffu);
            break;
        }
        case 32u:
            memcpy(dst, &sample, sizeof(sample));
            break;
        default:
            break;
    }
}

static inline int32_t avp_swr_read_interleaved_sample(avp_sw_sample_t data,
                                                      uint32_t sample_idx,
                                                      uint8_t ch,
                                                      uint8_t channels,
                                                      uint16_t bits_per_sample)
{
    const uint8_t *sample_ptr;

    sample_ptr = avp_swr_get_interleaved_sample_ptr(data,
                                                    sample_idx,
                                                    ch,
                                                    channels,
                                                    bits_per_sample);
    return avp_swr_read_sample(sample_ptr, bits_per_sample);
}

static inline void avp_swr_write_interleaved_sample(avp_sw_sample_t data,
                                                    uint32_t sample_idx,
                                                    uint8_t ch,
                                                    uint8_t channels,
                                                    uint16_t bits_per_sample,
                                                    int32_t sample)
{
    uint8_t *sample_ptr;

    sample_ptr = (uint8_t *)avp_swr_get_interleaved_sample_ptr(data,
                                                               sample_idx,
                                                               ch,
                                                               channels,
                                                               bits_per_sample);
    avp_swr_write_sample(sample_ptr, bits_per_sample, sample);
}

static inline int32_t avp_swr_read_planar_sample(avp_sw_sample_t data[],
                                                 uint32_t sample_idx,
                                                 uint8_t ch,
                                                 uint16_t bits_per_sample)
{
    const uint8_t *sample_ptr;

    sample_ptr = avp_swr_get_planar_sample_ptr(data,
                                               sample_idx,
                                               ch,
                                               bits_per_sample);
    return avp_swr_read_sample(sample_ptr, bits_per_sample);
}

static inline void avp_swr_write_planar_sample(avp_sw_sample_t data[],
                                               uint32_t sample_idx,
                                               uint8_t ch,
                                               uint16_t bits_per_sample,
                                               int32_t sample)
{
    uint8_t *sample_ptr;

    sample_ptr = (uint8_t *)avp_swr_get_planar_sample_ptr(data,
                                                          sample_idx,
                                                          ch,
                                                          bits_per_sample);
    avp_swr_write_sample(sample_ptr, bits_per_sample, sample);
}

static int32_t avp_swr_read_mixed_interleaved_channel(avp_sw_sample_t in,
                                                      uint32_t sample,
                                                      uint8_t out_ch,
                                                      uint8_t src_channels,
                                                      uint8_t dst_channels,
                                                      uint16_t bits_per_sample)
{
    uint8_t ch;
    int64_t mixed;

    if (src_channels == 1u) {
        return avp_swr_read_interleaved_sample(in, sample, 0u, src_channels, bits_per_sample);
    }

    if (dst_channels == 1u) {
        mixed = 0;
        for (ch = 0u; ch < src_channels; ch++) {
            mixed += avp_swr_read_interleaved_sample(in,
                                                     sample,
                                                     ch,
                                                     src_channels,
                                                     bits_per_sample);
        }
        return avp_clip_s32(mixed / src_channels);
    }

    if (out_ch < src_channels) {
        return avp_swr_read_interleaved_sample(in,
                                               sample,
                                               out_ch,
                                               src_channels,
                                               bits_per_sample);
    }

    mixed = 0;
    for (ch = 0u; ch < src_channels; ch++) {
        mixed += avp_swr_read_interleaved_sample(in,
                                                 sample,
                                                 ch,
                                                 src_channels,
                                                 bits_per_sample);
    }
    return avp_clip_s32(mixed / src_channels);
}

static int32_t avp_swr_read_mixed_planar_channel(avp_sw_sample_t in[],
                                                 uint32_t sample,
                                                 uint8_t out_ch,
                                                 uint8_t src_channels,
                                                 uint8_t dst_channels,
                                                 uint16_t bits_per_sample)
{
    uint8_t ch;
    int64_t mixed;

    if (src_channels == 1u) {
        return avp_swr_read_planar_sample(in, sample, 0u, bits_per_sample);
    }

    if (dst_channels == 1u) {
        mixed = 0;
        for (ch = 0u; ch < src_channels; ch++) {
            mixed += avp_swr_read_planar_sample(in, sample, ch, bits_per_sample);
        }
        return avp_clip_s32(mixed / src_channels);
    }

    if (out_ch < src_channels) {
        return avp_swr_read_planar_sample(in, sample, out_ch, bits_per_sample);
    }

    mixed = 0;
    for (ch = 0u; ch < src_channels; ch++) {
        mixed += avp_swr_read_planar_sample(in, sample, ch, bits_per_sample);
    }
    return avp_clip_s32(mixed / src_channels);
}

avp_status_t avp_bits_convert_interleaved(uint16_t src_bits_per_sample,
                                          uint16_t dst_bits_per_sample,
                                          uint8_t channels,
                                          avp_sw_sample_t in,
                                          avp_sw_sample_t out,
                                          uint32_t samples)
{
    uint32_t sample;
    uint8_t ch;

    if (in == NULL || out == NULL || avp_swr_check_sample_params(channels, src_bits_per_sample) == 0) {
        return AVP_EINVAL;
    }

    for (sample = 0u; sample < samples; sample++) {
        for (ch = 0u; ch < channels; ch++) {
            int32_t value = avp_swr_read_interleaved_sample(in,
                                                            sample,
                                                            ch,
                                                            channels,
                                                            src_bits_per_sample);
            avp_swr_write_interleaved_sample(out,
                                             sample,
                                             ch,
                                             channels,
                                             dst_bits_per_sample,
                                             value);
        }
    }

    return AVP_OK;
}

avp_status_t avp_bits_convert_planar(uint16_t src_bits_per_sample,
                                     uint16_t dst_bits_per_sample,
                                     uint8_t channels,
                                     avp_sw_sample_t in[],
                                     avp_sw_sample_t out[],
                                     uint32_t samples)
{
    uint32_t sample;
    uint8_t ch;

    if (!avp_swr_check_planar_buffer(in, channels) ||
        !avp_swr_check_planar_buffer(out, channels) ||
        avp_swr_check_sample_params(channels, src_bits_per_sample) == 0) {
        return AVP_EINVAL;
    }

    for (ch = 0u; ch < channels; ch++) {
        for (sample = 0u; sample < samples; sample++) {
            int32_t value = avp_swr_read_planar_sample(in,
                                                       sample,
                                                       ch,
                                                       src_bits_per_sample);
            avp_swr_write_planar_sample(out,
                                        sample,
                                        ch,
                                        dst_bits_per_sample,
                                        value);
        }
    }

    return AVP_OK;
}

avp_status_t avp_channel_convert_interleaved(uint8_t src_channels,
                                             uint8_t dst_channels,
                                             uint16_t bits_per_sample,
                                             avp_sw_sample_t in,
                                             avp_sw_sample_t out,
                                             uint32_t samples)
{
    uint32_t sample;
    uint8_t ch;

    if (in == NULL || out == NULL) {
        return AVP_EINVAL;
    }

    for (sample = 0u; sample < samples; sample++) {
        for (ch = 0u; ch < dst_channels; ch++) {
            int32_t value = avp_swr_read_mixed_interleaved_channel(in,
                                                                   sample,
                                                                   ch,
                                                                   src_channels,
                                                                   dst_channels,
                                                                   bits_per_sample);
            avp_swr_write_interleaved_sample(out,
                                             sample,
                                             ch,
                                             dst_channels,
                                             bits_per_sample,
                                             value);
        }
    }

    return AVP_OK;
}

avp_status_t avp_channel_convert_planar(uint8_t src_channels,
                                        uint8_t dst_channels,
                                        uint16_t bits_per_sample,
                                        avp_sw_sample_t in[],
                                        avp_sw_sample_t out[],
                                        uint32_t samples)
{
    uint32_t sample;
    uint8_t ch;

    if (!avp_swr_check_planar_buffer(in, src_channels) ||
        !avp_swr_check_planar_buffer(out, dst_channels) ||
        avp_swr_check_sample_params(dst_channels, bits_per_sample) == 0) {
        return AVP_EINVAL;
    }

    for (ch = 0u; ch < dst_channels; ch++) {
        for (sample = 0u; sample < samples; sample++) {
            int32_t value = avp_swr_read_mixed_planar_channel(in,
                                                              sample,
                                                              ch,
                                                              src_channels,
                                                              dst_channels,
                                                              bits_per_sample);
            avp_swr_write_planar_sample(out,
                                        sample,
                                        ch,
                                        bits_per_sample,
                                        value);
        }
    }

    return AVP_OK;
}

/* Reuse one mono filter across channels. Keep scratch space independent of
 * the buffer length, channel count and PCM alignment. */
static avp_status_t avp_swr_resample_channel(SpeexResamplerState *state,
                                             const uint8_t *in, uint32_t in_samples,
                                             uint8_t *out, uint32_t out_samples,
                                             uint16_t bits, size_t stride)
{
    enum { BLOCK = 128 };
    int16_t input[BLOCK], output[BLOCK];
    uint32_t latency = speex_resampler_get_input_latency(state);
    uint32_t offset = 0, available = 0;

    speex_resampler_skip_zeros(state);
    while (out_samples) {
        spx_uint32_t consumed;
        spx_uint32_t produced = out_samples < BLOCK ? out_samples : BLOCK;
        int err;

        if (!available && in_samples) {
            available = in_samples < BLOCK ? in_samples : BLOCK;
            for (uint32_t i = 0; i < available; i++) {
                input[i] = (int16_t)(avp_swr_read_sample(in + i * stride, bits) / 65536);
            }
            in_samples -= available;
            if (in_samples) {
                in += available * stride;
            }
            offset = 0;
        }

        /* Feed zeros only after the last real sample to drain the filter. */
        consumed = available ? available : latency;
        err = speex_resampler_process_int(state, 0, available ? input + offset : NULL,
                                          &consumed, output, &produced);
        if (err != RESAMPLER_ERR_SUCCESS || (!consumed && !produced)) {
            return AVP_IO;
        }
        if (available) {
            offset += consumed;
            available -= consumed;
        } else {
            latency -= consumed;
        }
        for (uint32_t i = 0; i < produced; i++) {
            avp_swr_write_sample(out + i * stride, bits, (int32_t)output[i] * 65536);
        }
        out_samples -= produced;
        if (out_samples) {
            out += produced * stride;
        }
    }
    return AVP_OK;
}

static avp_status_t avp_swr_convert_rate(uint32_t src_rate, uint32_t dst_rate,
                                         uint8_t channels, uint16_t bits,
                                         avp_sw_sample_t in[], uint32_t in_samples,
                                         avp_sw_sample_t out[], uint32_t *out_samples,
                                         avp_sample_layout_t layout)
{
    const int planar = layout == AVP_SAMPLE_LAYOUT_PLANAR;
    uint8_t planes = planar ? channels : 1;
    uint8_t bytes = avp_swr_get_sample_bytes(bits);
    size_t stride = planar ? bytes : bytes * channels;
    SpeexResamplerState *state;
    avp_status_t status = AVP_OK;
    uint32_t count;
    int err;

    if (!src_rate || !dst_rate || !channels || !bytes || !in_samples || !out_samples ||
        !avp_swr_check_planar_buffer(in, planes) || !avp_swr_check_planar_buffer(out, planes)) {
        return AVP_EINVAL;
    }
    if ((uint64_t)in_samples * dst_rate > (uint64_t)UINT32_MAX * src_rate) {
        return AVP_ERANGE;
    }
    count = avp_swr_get_out_samples(src_rate, dst_rate, in_samples);
    if (in_samples > SIZE_MAX / stride || count > SIZE_MAX / stride) {
        return AVP_ERANGE;
    }
    if (src_rate == dst_rate) {
        for (uint8_t p = 0; p < planes; p++) {
            memmove(out[p], in[p], in_samples * stride);
        }
        *out_samples = in_samples;
        return AVP_OK;
    }

    state = speex_resampler_init(1, src_rate, dst_rate, SPEEX_RESAMPLER_QUALITY_DEFAULT, &err);
    if (!state) {
        return err == RESAMPLER_ERR_ALLOC_FAILED ? AVP_ENOMEM : AVP_EUNSUPPORTED;
    }
    for (uint8_t ch = 0; ch < channels; ch++) {
        uint8_t plane = planar ? ch : 0;
        size_t offset = planar ? 0 : ch * bytes;

        if (ch) {
            speex_resampler_reset_mem(state);
        }
        status = avp_swr_resample_channel(state, (const uint8_t *)in[plane] + offset,
                                          in_samples, (uint8_t *)out[plane] + offset,
                                          count, bits, stride);
        if (status != AVP_OK) {
            break;
        }
    }
    speex_resampler_destroy(state);
    if (status == AVP_OK) {
        *out_samples = count;
    }
    return status;
}

struct avp_swr {
    SpeexResamplerState *state;
    uint32_t src_rate;
    uint32_t dst_rate;
    uint32_t skip;
    uint32_t phase;
    uint16_t bits;
    uint8_t channels;
    bool drained;
};

avp_status_t avp_swr_open(avp_swr_handle_t *handle,
                          uint32_t src_sample_rate,
                          uint32_t dst_sample_rate,
                          uint8_t channels,
                          uint16_t bits_per_sample,
                          uint8_t quality)
{
    avp_swr_handle_t swr;
    int err;

    if (!handle) {
        return AVP_EINVAL;
    }
    *handle = NULL;
    if (!src_sample_rate || !dst_sample_rate || quality > 10u ||
        !avp_swr_check_sample_params(channels, bits_per_sample)) {
        return AVP_EINVAL;
    }
    swr = avp_calloc(1, sizeof(*swr));
    if (!swr) {
        return AVP_ENOMEM;
    }
    swr->src_rate = src_sample_rate;
    swr->dst_rate = dst_sample_rate;
    swr->channels = channels;
    swr->bits = bits_per_sample;
    swr->phase = src_sample_rate - 1u;
    if (src_sample_rate != dst_sample_rate) {
        swr->state = speex_resampler_init(channels, src_sample_rate, dst_sample_rate, quality, &err);
        if (!swr->state) {
            avp_free(swr);
            return err == RESAMPLER_ERR_ALLOC_FAILED ? AVP_ENOMEM : AVP_EUNSUPPORTED;
        }
        speex_resampler_skip_zeros(swr->state);
        swr->skip = speex_resampler_get_input_latency(swr->state);
    }
    *handle = swr;
    return AVP_OK;
}

void avp_swr_close(avp_swr_handle_t handle)
{
    if (handle) {
        if (handle->state) {
            speex_resampler_destroy(handle->state);
        }
        avp_free(handle);
    }
}

/* Convert unaligned or non-PCM16 data in bounded, whole-frame chunks. */
static avp_status_t avp_swr_process_pcm(avp_swr_handle_t swr, const uint8_t *in,
                                        uint32_t frames, uint8_t *out, uint32_t remaining)
{
    enum { SAMPLES = 256 };
    int16_t input[SAMPLES], output[SAMPLES];
    uint32_t block = SAMPLES / swr->channels;
    size_t bytes = avp_swr_get_sample_bytes(swr->bits);

    while (frames) {
        spx_uint32_t consumed = frames < block ? frames : block;
        spx_uint32_t produced = block;

        if (in) {
            for (uint32_t i = 0; i < consumed * swr->channels; i++) {
                input[i] = (int16_t)(avp_swr_read_sample(in + i * bytes, swr->bits) / 65536);
            }
        }
        if (speex_resampler_process_interleaved_int(swr->state, in ? input : NULL, &consumed,
                                                    output, &produced) != RESAMPLER_ERR_SUCCESS ||
            (!consumed && !produced) || produced > remaining) {
            return AVP_IO;
        }
        for (uint32_t i = 0; i < produced * swr->channels; i++) {
            avp_swr_write_sample(out + i * bytes, swr->bits, (int32_t)output[i] * 65536);
        }
        if (in) {
            in += consumed * swr->channels * bytes;
        }
        out += produced * swr->channels * bytes;
        frames -= consumed;
        remaining -= produced;
    }
    return remaining ? AVP_IO : AVP_OK;
}

avp_status_t avp_sample_rate_convert_interleaved(avp_swr_handle_t handle,
                                                 avp_sw_sample_t in,
                                                 uint32_t in_samples,
                                                 avp_sw_sample_t out,
                                                 uint32_t *out_samples)
{
    uint32_t skip;
    uint64_t scaled, required;
    size_t stride;

    if (!handle || !out_samples || !out || (!in && in_samples) || (in && !in_samples)) {
        return AVP_EINVAL;
    }
    if (handle->drained) {
        *out_samples = 0;
        return in ? AVP_EINVAL : AVP_OK;
    }
    if (!in && handle->state) {
        in_samples = speex_resampler_get_input_latency(handle->state);
    }

    /* Account for initial latency and carry the rounding remainder across
     * calls. Check capacity before advancing any channel's filter state. */
    skip = in_samples < handle->skip ? in_samples : handle->skip;
    scaled = (uint64_t)(in_samples - skip) * handle->dst_rate + handle->phase;
    required = scaled / handle->src_rate;
    stride = handle->channels * avp_swr_get_sample_bytes(handle->bits);
    if (required > UINT32_MAX || required > SIZE_MAX / stride || in_samples > SIZE_MAX / stride) {
        return AVP_ERANGE;
    }
    if (*out_samples < required) {
        *out_samples = (uint32_t)required;
        return AVP_EBUFFER;
    }

    if (!handle->state) {
        if (in) {
            memmove(out, in, in_samples * stride);
        }
    } else if (handle->bits == 16u && !(((uintptr_t)in | (uintptr_t)out) & 1u)) {
        spx_uint32_t consumed = in_samples;
        /* Speex needs nonzero capacity to consume samples during startup. */
        spx_uint32_t produced = required ? (uint32_t)required : 1u;
        if (speex_resampler_process_interleaved_int(handle->state, in, &consumed, out,
                                                    &produced) != RESAMPLER_ERR_SUCCESS ||
            consumed != in_samples || produced != required) {
            return AVP_IO;
        }
    } else if (avp_swr_process_pcm(handle, in, in_samples, out, (uint32_t)required) != AVP_OK) {
        return AVP_IO;
    }
    handle->skip -= skip;
    handle->phase = (uint32_t)(scaled % handle->src_rate);
    handle->drained = !in;
    *out_samples = (uint32_t)required;
    return AVP_OK;
}

avp_status_t avp_sample_rate_convert_planar(uint32_t src_sample_rate,
                                            uint32_t dst_sample_rate,
                                            uint8_t channels,
                                            uint16_t bits_per_sample,
                                            avp_sw_sample_t in[],
                                            uint32_t in_samples,
                                            avp_sw_sample_t out[],
                                            uint32_t *out_samples)
{
    return avp_swr_convert_rate(src_sample_rate, dst_sample_rate, channels, bits_per_sample,
                                in, in_samples, out, out_samples, AVP_SAMPLE_LAYOUT_PLANAR);
}

avp_status_t avp_swr_planar2interleave(uint8_t channels,
                                       uint16_t bits_per_sample,
                                       avp_sw_sample_t in[],
                                       avp_sw_sample_t out,
                                       uint32_t samples)
{
    uint32_t sample;
    uint8_t ch;

    if (!avp_swr_check_planar_buffer(in, channels) ||
        out == NULL ||
        avp_swr_check_sample_params(channels, bits_per_sample) == 0) {
        return AVP_EINVAL;
    }

    for (sample = 0u; sample < samples; sample++) {
        for (ch = 0u; ch < channels; ch++) {
            int32_t value = avp_swr_read_planar_sample(in,
                                                       sample,
                                                       ch,
                                                       bits_per_sample);
            avp_swr_write_interleaved_sample(out,
                                             sample,
                                             ch,
                                             channels,
                                             bits_per_sample,
                                             value);
        }
    }

    return AVP_OK;
}

avp_status_t avp_swr_interleave2planar(uint8_t channels,
                                       uint16_t bits_per_sample,
                                       avp_sw_sample_t in,
                                       avp_sw_sample_t out[],
                                       uint32_t samples)
{
    uint32_t sample;
    uint8_t ch;

    if (in == NULL ||
        !avp_swr_check_planar_buffer(out, channels) ||
        avp_swr_check_sample_params(channels, bits_per_sample) == 0) {
        return AVP_EINVAL;
    }

    for (sample = 0u; sample < samples; sample++) {
        for (ch = 0u; ch < channels; ch++) {
            int32_t value = avp_swr_read_interleaved_sample(in,
                                                            sample,
                                                            ch,
                                                            channels,
                                                            bits_per_sample);
            avp_swr_write_planar_sample(out,
                                        sample,
                                        ch,
                                        bits_per_sample,
                                        value);
        }
    }

    return AVP_OK;
}
