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

int32_t WebRtcSpl_Sqrt(int32_t value)
{
    if (value == 0) {
        return 0;
    }

    /* Preserve WebRTC's fixed-point polynomial and intermediate truncations.
     * Its result is sqrt(abs(value)), not a Q31 square root. */
    int32_t magnitude = __nds__kabsw(value);
    int shift = __nds__clrs32(magnitude);
    int32_t normalized = __nds__kaddw(magnitude << shift, 32768) >> 16;
    int32_t half = normalized << 15;
    int32_t x = (half - 0x40000000) >> 16;
    int32_t x2 = __nds__smbb16(x, x);
    int32_t neg_square = (-x2) >> 15;
    int32_t x4 = __nds__smbb16(neg_square, neg_square) >> 15;
    int32_t x5 = __nds__smbb16(x, x4) >> 15;
    int32_t result = half + 0x40000000 - x2;

    result -= 40960 * x4;
    result += 57344 * x5;
    result += __nds__smbb16(x, x2 >> 15);
    int32_t rounded = (int16_t)(((uint32_t)result + 32768u) >> 16);
    if ((shift & 1) == 0) {
        rounded = (__nds__smbb16(rounded, 23170) + 16384) >> 15;
        rounded = (rounded & 0x7fff) * 2;
    }
    return (rounded & 0xffff) >> (shift / 2);
}
