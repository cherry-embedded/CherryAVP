/*
 * Copyright (c) 2026, sakumisu
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include "g722_common.h"

/*
 * The SB-ADPCM tables and state update flow follow the public-domain
 * SpanDSP/WebRTC G.722 decoder by Steve Underwood, based in part on the
 * CMU single-channel G.722 codec.
 */

static const int32_t g722_wl[8] = {
    -60, -30, 58, 172, 334, 538, 1198, 3042
};

static const int32_t g722_rl42[16] = {
    0, 7, 6, 5, 4, 3, 2, 1,
    7, 6, 5, 4, 3, 2, 1, 0
};

static const int32_t g722_ilb[32] = {
    2048, 2093, 2139, 2186, 2233, 2282, 2332,
    2383, 2435, 2489, 2543, 2599, 2656, 2714,
    2774, 2834, 2896, 2960, 3025, 3091, 3158,
    3228, 3298, 3371, 3444, 3520, 3597, 3676,
    3756, 3838, 3922, 4008
};

static const int32_t g722_wh[3] = {
    0, -214, 798
};

static const int32_t g722_rh2[4] = {
    2, 1, 2, 1
};

static const int32_t g722_qm2[4] = {
    -7408, -1616, 7408, 1616
};

const int32_t g722_qm4[16] = {
    0, -20456, -12896, -8968,
    -6288, -4240, -2584, -1200,
    20456, 12896, 8968, 6288,
    4240, 2584, 1200, 0
};

const int32_t g722_qmf_coeffs[12] = {
    3, -11, 12, 32, -210, 951, 3876, -805, 362, -156, 53, -11
};

int16_t g722_saturate_int16(int32_t sample)
{
    if (sample > 32767) {
        return 32767;
    }
    if (sample < -32768) {
        return -32768;
    }
    return (int16_t)sample;
}

static void g722_block4(g722_state_t *state, uint32_t band, int32_t d)
{
    g722_band_state_t *b = &state->band[band];
    int32_t wd1;
    int32_t wd2;
    int32_t wd3;
    int32_t i;

    b->d[0] = d;
    b->r[0] = g722_saturate_int16(b->s + d);
    b->p[0] = g722_saturate_int16(b->sz + d);

    for (i = 0; i < 3; i++) {
        b->sg[i] = b->p[i] >> 15;
    }
    wd1 = g722_saturate_int16(b->a[1] * 4);
    wd2 = b->sg[0] == b->sg[1] ? -wd1 : wd1;
    if (wd2 > 32767) {
        wd2 = 32767;
    }
    wd3 = b->sg[0] == b->sg[2] ? 128 : -128;
    wd3 += wd2 >> 7;
    wd3 += (b->a[2] * 32512) >> 15;
    if (wd3 > 12288) {
        wd3 = 12288;
    } else if (wd3 < -12288) {
        wd3 = -12288;
    }
    b->ap[2] = wd3;

    b->sg[0] = b->p[0] >> 15;
    b->sg[1] = b->p[1] >> 15;
    wd1 = b->sg[0] == b->sg[1] ? 192 : -192;
    wd2 = (b->a[1] * 32640) >> 15;
    b->ap[1] = g722_saturate_int16(wd1 + wd2);
    wd3 = g722_saturate_int16(15360 - b->ap[2]);
    if (b->ap[1] > wd3) {
        b->ap[1] = wd3;
    } else if (b->ap[1] < -wd3) {
        b->ap[1] = -wd3;
    }

    wd1 = d == 0 ? 0 : 128;
    b->sg[0] = d >> 15;
    for (i = 1; i < 7; i++) {
        b->sg[i] = b->d[i] >> 15;
        wd2 = b->sg[i] == b->sg[0] ? wd1 : -wd1;
        wd3 = (b->b[i] * 32640) >> 15;
        b->bp[i] = g722_saturate_int16(wd2 + wd3);
    }

    for (i = 6; i > 0; i--) {
        b->d[i] = b->d[i - 1];
        b->b[i] = b->bp[i];
    }
    for (i = 2; i > 0; i--) {
        b->r[i] = b->r[i - 1];
        b->p[i] = b->p[i - 1];
        b->a[i] = b->ap[i];
    }

    wd1 = g722_saturate_int16(b->r[1] + b->r[1]);
    wd1 = (b->a[1] * wd1) >> 15;
    wd2 = g722_saturate_int16(b->r[2] + b->r[2]);
    wd2 = (b->a[2] * wd2) >> 15;
    b->sp = g722_saturate_int16(wd1 + wd2);

    b->sz = 0;
    for (i = 6; i > 0; i--) {
        wd1 = g722_saturate_int16(b->d[i] + b->d[i]);
        b->sz += (b->b[i] * wd1) >> 15;
    }
    b->sz = g722_saturate_int16(b->sz);

    b->s = g722_saturate_int16(b->sp + b->sz);
}

void g722_init(g722_state_t *state,
               uint32_t sample_rate,
               uint32_t bitrate,
               uint8_t packed)
{
    memset(state, 0, sizeof(*state));

    state->sample_rate = sample_rate;
    state->bitrate = bitrate;
    if (bitrate == 48000u) {
        state->bits_per_code = 6u;
    } else if (bitrate == 56000u) {
        state->bits_per_code = 7u;
    } else {
        state->bits_per_code = 8u;
        state->bitrate = 64000u;
    }
    state->eight_k = sample_rate == 8000u ? 1u : 0u;
    state->packed = packed != 0u && state->bits_per_code != 8u ? 1u : 0u;
    state->band[0].det = 32;
    state->band[1].det = 8;
}

g722_state_t *g722_create(const g722_dec_config_t *config)
{
    if (!config || config->channels != 1 ||
        (config->sample_rate != 8000 && config->sample_rate != 16000) ||
        (config->bitrate && config->bitrate != 48000 && config->bitrate != 56000 &&
         config->bitrate != 64000)) {
        return NULL;
    }
    g722_state_t *state = avp_malloc(sizeof(*state));
    if (state) {
        g722_init(state, config->sample_rate, config->bitrate, config->packed);
    }
    return state;
}

static void g722_update_band(g722_state_t *state, unsigned band, int32_t delta,
                             int32_t adjustment, int32_t shift)
{
    g722_band_state_t *b = &state->band[band];
    int32_t nb = ((b->nb * 127) >> 7) + adjustment;
    int32_t limit = (shift + 1) * 2048;
    b->nb = nb < 0 ? 0 : (nb > limit ? limit : nb);
    int32_t scale = g722_ilb[(b->nb >> 6) & 31];
    shift -= b->nb >> 11;
    b->det = (shift < 0 ? scale << -shift : scale >> shift) << 2;
    g722_block4(state, band, delta);
}

void g722_update_low(g722_state_t *state, unsigned code)
{
    int32_t delta = (state->band[0].det * g722_qm4[code]) >> 15;
    g722_update_band(state, 0, delta, g722_wl[g722_rl42[code]], 8);
}

int32_t g722_update_high(g722_state_t *state, unsigned code)
{
    int32_t delta = (state->band[1].det * g722_qm2[code]) >> 15;
    int32_t sample = state->band[1].s + delta;
    g722_update_band(state, 1, delta, g722_wh[g722_rh2[code]], 10);
    return sample;
}
