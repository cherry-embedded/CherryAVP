/* SPDX-License-Identifier: Apache-2.0 */
#ifndef G722_COMMON_H
#define G722_COMMON_H

#include "g722_codec.h"

typedef struct {
    int32_t s;
    int32_t sp;
    int32_t sz;
    int32_t r[3];
    int32_t a[3];
    int32_t ap[3];
    int32_t p[3];
    int32_t d[7];
    int32_t b[7];
    int32_t bp[7];
    int32_t sg[7];
    int32_t nb;
    int32_t det;
} g722_band_state_t;

typedef struct {
    uint32_t sample_rate;
    uint32_t bitrate;
    uint8_t bits_per_code;
    uint8_t packed;
    uint8_t eight_k;
    int32_t x[24];
    g722_band_state_t band[2];
    uint32_t bit_buffer;
    uint8_t bits;
} g722_state_t;

extern const int32_t g722_qmf_coeffs[12];
extern const int32_t g722_qm4[16];

int16_t g722_saturate_int16(int32_t sample);
g722_state_t *g722_create(const g722_dec_config_t *config);
void g722_init(g722_state_t *state, uint32_t sample_rate, uint32_t bitrate, uint8_t packed);
void g722_update_low(g722_state_t *state, unsigned code);
int32_t g722_update_high(g722_state_t *state, unsigned code);

#endif
