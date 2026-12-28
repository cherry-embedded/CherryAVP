/*
 * Copyright (c) 2026, sakumisu
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#ifndef ADPCM_COMMON_H
#define ADPCM_COMMON_H
#include "adpcm_codec.h"

typedef struct {
    int32_t predictor;
    int32_t step_index;
} adpcm_ima_channel_state_t;

extern const int16_t adpcm_ima_step_table[89];

int16_t adpcm_ima_decode_nibble(adpcm_ima_channel_state_t *state, uint8_t nibble);
uint32_t adpcm_ima_samples_per_block(uint16_t block_align, uint16_t channels);

#endif
