/*
 * Copyright (c) 2026, sakumisu
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#if !defined(CONFIG_CHERRYAVP_WEBRTC_OVERRIDE)
#error "This file is only used when CONFIG_CHERRYAVP_WEBRTC_OVERRIDE is defined"
#endif

#include "webrtc/common_audio/signal_processing/include/signal_processing_library.h"

int32_t WebRtcSpl_SqrtFloor(int32_t value)
{
    if (value <= 0) {
        return 0;
    }

    /* FSQRT.S can round across an integer boundary. Check the original
     * integer, including squares above the exact range of binary32. */
    uint32_t n = (uint32_t)value;
    uint32_t root = (uint32_t)__builtin_sqrtf((float)n);
    if (root * root > n) {
        return (int32_t)root - 1;
    }
    return (int32_t)root + ((root + 1u) * (root + 1u) <= n);
}
