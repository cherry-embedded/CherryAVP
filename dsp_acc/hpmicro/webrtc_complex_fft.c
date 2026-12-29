/*
 * Copyright (c) 2026, sakumisu
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#if !defined(CONFIG_CHERRYAVP_WEBRTC_OVERRIDE)
#error "This file is only used when CONFIG_CHERRYAVP_WEBRTC_OVERRIDE is defined"
#endif

#include "hpm_math.h"
#include "webrtc/common_audio/signal_processing/complex_fft_tables.h"
#include "webrtc/common_audio/signal_processing/include/signal_processing_library.h"

/* Pack real in the low half and imaginary in the high half. Twiddles are
 * bounded by 32767, so the cross product cannot saturate KMXDA. */
static inline int complex_fft(int16_t *data, int stages, int high_accuracy, int inverse)
{
    if ((unsigned int)stages > 10u) {
        return -1;
    }

    int n = 1 << stages;
    int scale = 0;
    int shift = 1;
    int peak = inverse && stages ? WebRtcSpl_MaxAbsValueW16(data, 2 * n) : 0;

    for (int span = 1, k = 9; span < n; span <<= 1, k--) {
        uint32_t maxima = 0;
        if (inverse) {
            shift = (peak > 13573) + (peak > 27146);
            scale += shift;
        }

        for (int m = 0; m < span; m++) {
            int index = m << k;
            int32_t wi = kSinTable1024[index];
            int32_t wr = kSinTable1024[index + 256];
            uint32_t twiddle = __nds__pkbb16(inverse ? wi : -wi, wr);

            for (int i = m; i < n; i += 2 * span) {
                int16_t *a = data + 2 * i;
                int16_t *b = a + 2 * span;
                uint32_t z = __nds__pkbb16(b[1], b[0]);
                int32_t re = __nds__smdrs(twiddle, z);
                int32_t im = __nds__kmxda(twiddle, z);
                int32_t ar = a[0];
                int32_t ai = a[1];

                if (high_accuracy) {
                    /* Keep both WebRTC rounding steps, including negative ties. */
                    re = __nds__sra_u(re, 1);
                    im = __nds__sra_u(im, 1);
                    ar *= 16384;
                    ai *= 16384;
                    b[0] = (int16_t)__nds__sra_u(ar - re, shift + 14);
                    b[1] = (int16_t)__nds__sra_u(ai - im, shift + 14);
                    a[0] = (int16_t)__nds__sra_u(ar + re, shift + 14);
                    a[1] = (int16_t)__nds__sra_u(ai + im, shift + 14);
                } else {
                    re >>= 15;
                    im >>= 15;
                    b[0] = (int16_t)((ar - re) >> shift);
                    b[1] = (int16_t)((ai - im) >> shift);
                    a[0] = (int16_t)((ar + re) >> shift);
                    a[1] = (int16_t)((ai + im) >> shift);
                }

                /* Collect the next IFFT stage's peak after narrowing to S16. */
                if (inverse && 2 * span < n) {
                    uint32_t lo = __nds__pkbb16(a[1], a[0]);
                    uint32_t hi = __nds__pkbb16(b[1], b[0]);
                    maxima = __nds__smax16(maxima, __nds__kabs16(lo));
                    maxima = __nds__smax16(maxima, __nds__kabs16(hi));
                }
            }
        }
        if (inverse) {
            peak = __nds__maxw(maxima >> 16, maxima & 0xffffu);
        }
    }
    return scale;
}

int WebRtcSpl_ComplexFFT(int16_t frfi[], int stages, int mode)
{
    return complex_fft(frfi, stages, mode != 0, 0);
}

int WebRtcSpl_ComplexIFFT(int16_t frfi[], int stages, int mode)
{
    return complex_fft(frfi, stages, mode != 0, 1);
}
