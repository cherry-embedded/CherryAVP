/*
 * Copyright (c) 2026, sakumisu
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#if !defined(CONFIG_CHERRYAVP_WEBRTC_OVERRIDE)
#error "This file is only used when CONFIG_CHERRYAVP_WEBRTC_OVERRIDE is defined"
#endif

#include <string.h>
#include "hpm_math.h"
#include "webrtc/modules/audio_processing/ns/nsx_core.h"

/* NSX operates on 128 or 256 samples. Pack two adjacent samples without
 * assuming word alignment of the caller's audio or the NSX state fields. */
static inline uint32_t load_pair(const int16_t *src)
{
    return __nds__pkbb16(src[1], src[0]);
}

static inline void store_pair(int16_t *dst, uint32_t value)
{
    dst[0] = (int16_t)value;
    dst[1] = (int16_t)(value >> 16);
}

static inline uint32_t apply_window(const int16_t *samples, const int16_t *window)
{
    uint64_t product = __nds__smul16(load_pair(samples), load_pair(window));
    int32_t lo = (int32_t)product;
    int32_t hi = (int32_t)(product >> 32);

    return __nds__pkbb16(__nds__sra_u(hi, 14), __nds__sra_u(lo, 14));
}

static void prepare_spectrum(NoiseSuppressionFixedC *inst, int16_t *freq_buf)
{
    size_t length = inst->magnLen;

    for (size_t i = 0; i < length; i++) {
        int32_t gain = (int16_t)inst->noiseSupFilter[i];
        int32_t re = __nds__smbb16(inst->real[i], gain);
        int32_t im = __nds__smbb16(inst->imag[i], gain);

        inst->real[i] = (int16_t)(re >> 14);
        inst->imag[i] = (int16_t)(im >> 14);
        freq_buf[2 * i] = (int16_t)(re >> 14);
        freq_buf[2 * i + 1] = (int16_t)-(im >> 14);
    }
}

static void analysis_update(NoiseSuppressionFixedC *inst, int16_t *out, int16_t *speech)
{
    size_t length = inst->anaLen;
    size_t block = inst->blockLen10ms;
    size_t overlap = length - block;

    memcpy(inst->analysisBuffer, inst->analysisBuffer + block, overlap * sizeof(int16_t));
    memcpy(inst->analysisBuffer + overlap, speech, block * sizeof(int16_t));
    for (size_t i = 0; i < length; i += 2) {
        store_pair(out + i, apply_window(inst->analysisBuffer + i, inst->window + i));
    }
}

static void synthesis_update(NoiseSuppressionFixedC *inst, int16_t *out, int16_t gain)
{
    uint32_t gains = __nds__pkbb16(gain, gain);
    size_t length = inst->anaLen;
    size_t block = inst->blockLen10ms;
    size_t overlap = length - block;

    for (size_t i = 0; i < length; i += 2) {
        uint32_t pair = apply_window(inst->real + i, inst->window + i);
        uint64_t product = __nds__smul16(pair, gains);
        int32_t lo = __nds__sra_u((int32_t)product, 13);
        int32_t hi = __nds__sra_u((int32_t)(product >> 32), 13);
        uint32_t scaled = __nds__pkbb16(__nds__sclip32(hi, 15), __nds__sclip32(lo, 15));

        pair = __nds__kadd16(load_pair(inst->synthesisBuffer + i), scaled);
        if (i < block) {
            store_pair(out + i, pair);
        } else {
            store_pair(inst->synthesisBuffer + (i - block), pair);
        }
    }
    memset(inst->synthesisBuffer + overlap, 0, block * sizeof(int16_t));
}

static void normalize_real_buffer(NoiseSuppressionFixedC *inst, const int16_t *in, int16_t *out)
{
    size_t length = inst->anaLen;
    int shift = inst->normData;

    /* NSX aligns both FFT work arrays to 32 bytes. */
    for (size_t i = 0; i < length; i += 2) {
        uint32_t pair;

        __builtin_memcpy(&pair, __builtin_assume_aligned(in + i, 4), sizeof(pair));
        pair = __nds__sll16(pair, shift);
        __builtin_memcpy(__builtin_assume_aligned(out + i, 4), &pair, sizeof(pair));
    }
}

static void denormalize(NoiseSuppressionFixedC *inst, int16_t *in, int factor)
{
    size_t length = inst->anaLen;
    int shift = __nds__minw(factor - inst->normData, 15);

    for (size_t i = 0; i < length; i += 2) {
        store_pair(inst->real + i, __nds__kslra16(load_pair(in + i), shift));
    }
}

void WebRtcNsx_Init_custom(void)
{
    WebRtcNsx_PrepareSpectrum = prepare_spectrum;
    WebRtcNsx_SynthesisUpdate = synthesis_update;
    WebRtcNsx_AnalysisUpdate = analysis_update;
    WebRtcNsx_Denormalize = denormalize;
    WebRtcNsx_NormalizeRealBuffer = normalize_real_buffer;
}
