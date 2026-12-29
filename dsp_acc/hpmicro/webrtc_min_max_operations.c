/*
 * Copyright (c) 2026, sakumisu
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#if !defined(CONFIG_CHERRYAVP_WEBRTC_OVERRIDE)
#error "This file is only used when CONFIG_CHERRYAVP_WEBRTC_OVERRIDE is defined"
#endif

#include "hpm_math.h"
#include "webrtc/common_audio/signal_processing/include/signal_processing_library.h"

/* Peel an unaligned halfword before loading pairs. */
static inline int16_t extrema_w16(const int16_t *vector, size_t length, int absolute, int minimum)
{
    int32_t result = minimum ? INT16_MAX : INT16_MIN;
    uint32_t pair = __nds__pkbb16(result, result);

    if (length && ((uintptr_t)vector & 3u)) {
        result = *vector++;
        length--;
        if (absolute) {
            result = __nds__kabsw(result);
        }
    }
    #pragma GCC unroll 8
    while (length >= 2) {
        uint32_t v;
        __builtin_memcpy(&v, __builtin_assume_aligned(vector, 4), sizeof(v));
        if (absolute) {
            v = __nds__kabs16(v);
        }
        pair = minimum ? __nds__smin16(pair, v) : __nds__smax16(pair, v);
        vector += 2;
        length -= 2;
    }
    if (length) {
        int32_t tail = absolute ? __nds__kabsw(*vector) : *vector;
        result = minimum ? __nds__minw(result, tail) : __nds__maxw(result, tail);
    }
    int32_t lo = (int16_t)pair;
    int32_t hi = (int16_t)(pair >> 16);
    if (minimum) {
        return (int16_t)__nds__minw(result, __nds__minw(lo, hi));
    }
    return (int16_t)__nds__sclip32(__nds__maxw(result, __nds__maxw(lo, hi)), 15);
}

int16_t WebRtcSpl_MaxAbsValueW16C(const int16_t *vector, size_t length)
{
    return extrema_w16(vector, length, 1, 0);
}

int32_t WebRtcSpl_MaxAbsValueW32C(const int32_t *vector, size_t length)
{
    int32_t result = 0;

    for (size_t i = 0; i < length; i++) {
        result = __nds__maxw(result, __nds__kabsw(vector[i]));
    }
    return result;
}

int16_t WebRtcSpl_MaxValueW16C(const int16_t *vector, size_t length)
{
    return extrema_w16(vector, length, 0, 0);
}

int32_t WebRtcSpl_MaxValueW32C(const int32_t *vector, size_t length)
{
    int32_t result = INT32_MIN;

    for (size_t i = 0; i < length; i++) {
        result = __nds__maxw(result, vector[i]);
    }
    return result;
}

int16_t WebRtcSpl_MinValueW16C(const int16_t *vector, size_t length)
{
    return extrema_w16(vector, length, 0, 1);
}

int32_t WebRtcSpl_MinValueW32C(const int32_t *vector, size_t length)
{
    int32_t result = INT32_MAX;

    for (size_t i = 0; i < length; i++) {
        result = __nds__minw(result, vector[i]);
    }
    return result;
}

size_t WebRtcSpl_MaxAbsIndexW16(const int16_t *vector, size_t length)
{
    int32_t maximum = 0;
    size_t index = 0;

    for (size_t i = 0; i < length; i++) {
        /* Unlike KABS16, KABSW preserves the magnitude of INT16_MIN. */
        int32_t magnitude = __nds__kabsw(vector[i]);
        if (magnitude > maximum) {
            maximum = magnitude;
            index = i;
        }
    }
    return index;
}

size_t WebRtcSpl_MaxIndexW16(const int16_t *vector, size_t length)
{
    size_t index = 0;

    for (size_t i = 1; i < length; i++) {
        if (vector[i] > vector[index]) {
            index = i;
        }
    }
    return index;
}

size_t WebRtcSpl_MaxIndexW32(const int32_t *vector, size_t length)
{
    size_t index = 0;

    for (size_t i = 1; i < length; i++) {
        if (vector[i] > vector[index]) {
            index = i;
        }
    }
    return index;
}

size_t WebRtcSpl_MinIndexW16(const int16_t *vector, size_t length)
{
    size_t index = 0;

    for (size_t i = 1; i < length; i++) {
        if (vector[i] < vector[index]) {
            index = i;
        }
    }
    return index;
}

size_t WebRtcSpl_MinIndexW32(const int32_t *vector, size_t length)
{
    size_t index = 0;

    for (size_t i = 1; i < length; i++) {
        if (vector[i] < vector[index]) {
            index = i;
        }
    }
    return index;
}
