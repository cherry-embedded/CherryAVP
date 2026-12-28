/*
 * Copyright (c) 2026, sakumisu
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include "adpcm_common.h"

static const int8_t adpcm_ima_index_table[16] = {
    -1, -1, -1, -1, 2, 4, 6, 8,
    -1, -1, -1, -1, 2, 4, 6, 8
};

const int16_t adpcm_ima_step_table[89] = {
    7, 8, 9, 10, 11, 12, 13, 14,
    16, 17, 19, 21, 23, 25, 28, 31,
    34, 37, 41, 45, 50, 55, 60, 66,
    73, 80, 88, 97, 107, 118, 130, 143,
    157, 173, 190, 209, 230, 253, 279, 307,
    337, 371, 408, 449, 494, 544, 598, 658,
    724, 796, 876, 963, 1060, 1166, 1282, 1411,
    1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024,
    3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484,
    7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899,
    15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794,
    32767
};

int16_t adpcm_ima_decode_nibble(adpcm_ima_channel_state_t *state,
                                uint8_t nibble)
{
    int32_t step;
    int32_t diff;

    step = adpcm_ima_step_table[state->step_index];
    diff = step >> 3;

    if ((nibble & 1u) != 0u) {
        diff += step >> 2;
    }
    if ((nibble & 2u) != 0u) {
        diff += step >> 1;
    }
    if ((nibble & 4u) != 0u) {
        diff += step;
    }

    if ((nibble & 8u) != 0u) {
        state->predictor -= diff;
    } else {
        state->predictor += diff;
    }

    if (state->predictor > 32767) {
        state->predictor = 32767;
    } else if (state->predictor < -32768) {
        state->predictor = -32768;
    }

    state->step_index += adpcm_ima_index_table[nibble & 0x0fu];
    if (state->step_index < 0) {
        state->step_index = 0;
    } else if (state->step_index > 88) {
        state->step_index = 88;
    }

    return (int16_t)state->predictor;
}

uint32_t adpcm_ima_samples_per_block(uint16_t block_align,
                                     uint16_t channels)
{
    uint32_t header_size;

    if (channels == 0u) {
        return 0u;
    }

    header_size = (uint32_t)channels * 4u;
    if (block_align < header_size) {
        return 0u;
    }

    return (((uint32_t)block_align - header_size) * 2u) /
               (uint32_t)channels +
           1u;
}
