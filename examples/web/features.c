// SPDX-License-Identifier: Apache-2.0
#include "avp_mfcc.h"
#include "avp_bfcc.h"
#include "tlsf_port.h"
#include <emscripten.h>

EM_JS(void, feature_row, (const float *values, unsigned count), {
    Module['row'](HEAPF32.subarray(values >> 2, (values >> 2) + count));
});

// Match the native demos, with the high edge limited by the input sample rate.
int extract(const int16_t *pcm, uint32_t samples, uint32_t rate, int bark)
{
    avp_mfcc_t *mel = NULL;
    avp_bfcc_t *bark_ctx = NULL;
    uint32_t step;
    int st;

    if (!pcm || rate < 8000 || rate > 192000) {
        return AVP_EINVAL;
    }
    avp_mem_init();
    if (bark) {
        avp_bfcc_config_t config = {
            .sample_rate = rate,
            .window = { 10, 10 },
            .filterbank = { 22, 80, rate < 15200 ? rate / 2 : 7600 },
            .num_coefficients = 22,
        };
        st = avp_bfcc_open(&config, &bark_ctx);
        if (st != AVP_OK) {
            return st;
        }
        step = avp_bfcc_get_step_samples(bark_ctx);
    } else {
        avp_mfcc_config_t config = {
            .sample_rate = rate,
            .window = { 30, 20 },
            .filterbank = { 40, 125, rate < 15000 ? rate / 2 : 7500 },
            .num_coefficients = 13,
        };
        st = avp_mfcc_open(&config, &mel);
        if (st != AVP_OK) {
            return st;
        }
        step = avp_mfcc_get_step_samples(mel);
    }

    while (samples > 0) {
        uint32_t n = samples < step ? samples : step;
        uint32_t consumed = 0;
        if (bark) {
            avp_bfcc_frame_t frame;
            st = avp_bfcc_process(bark_ctx, pcm, n, &consumed, &frame);
            if (st == AVP_OK && frame.bfcc_size) {
                feature_row(frame.bfcc_value, frame.bfcc_size);
            }
        } else {
            avp_mfcc_frame_t frame;
            st = avp_mfcc_process(mel, pcm, n, &consumed, &frame);
            if (st == AVP_OK && frame.mfcc_size) {
                feature_row(frame.mfcc_value, frame.mfcc_size);
            }
        }
        if (st != AVP_OK || !consumed || consumed > n) {
            break;
        }
        pcm += consumed;
        samples -= consumed;
    }
    avp_mfcc_close(mel);
    avp_bfcc_close(bark_ctx);
    return st == AVP_OK && samples ? AVP_EINVAL : st;
}

// Use the same fixed-point real FFT as the feature processors, before filtering.
#define FIXED_POINT 16
#include "kiss_fftr.h"
#include <math.h>
#include <stdlib.h>

int spectrogram(const int16_t *pcm, unsigned length, unsigned hop, unsigned frames,
                unsigned columns, unsigned nfft, float *output)
{
    if (length < 2 || nfft < length || !columns || columns > frames) {
        return AVP_EINVAL;
    }
    kiss_fftr_cfg cfg = kiss_fftr_alloc(nfft, 0, NULL, NULL);
    float *window = malloc(length * sizeof(*window));
    int16_t *input = calloc(nfft, sizeof(*input));
    kiss_fft_cpx *bins = malloc((nfft / 2 + 1) * sizeof(*bins));
    int result = -1;
    if (!cfg || !window || !input || !bins) {
        goto out;
    }
    double weight = 0;
    for (unsigned i = 0; i < length; i++) {
        window[i] = 0.5 - 0.5 * cos(2.0 * M_PI * i / length);
        weight += window[i];
    }
    for (unsigned col = 0; col < columns; col++) {
        unsigned frame = (uint64_t)col * frames / columns;
        const int16_t *src = pcm + frame * hop;
        int peak = 1;
        for (unsigned i = 0; i < length; i++) {
            int value = abs(src[i]);
            if (value > peak) {
                peak = value;
            }
        }
        // Recover quiet signals before the Q15 FFT, then undo the gain.
        double gain = 32767.0 / peak;
        for (unsigned i = 0; i < length; i++) {
            input[i] = (int16_t)(src[i] * window[i] * gain);
        }
        kiss_fftr(cfg, input, bins);
        double scale = nfft / (32768.0 * weight * gain);
        for (unsigned k = 0; k <= nfft / 2; k++) {
            double re = bins[k].r, im = bins[k].i;
            double factor = (k && k < nfft / 2) ? 2 * scale : scale;
            double power = (re * re + im * im) * factor * factor;
            *output++ = power < 1e-12 ? -120 : 10 * log10(power);
        }
    }
    result = AVP_OK;
out:
    free(bins);
    free(input);
    free(window);
    free(cfg);
    return result;
}
