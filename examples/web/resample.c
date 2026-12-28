// SPDX-License-Identifier: Apache-2.0
#include "avp_swr.h"
#include "tlsf_port.h"

/* One worker owns a stream. Keep filter history across all 4096-frame blocks. */
int resample(uint8_t *input, uint32_t frames, uint8_t *output, uint32_t capacity,
             uint32_t src_rate, uint32_t dst_rate, unsigned channels, unsigned bits,
             unsigned quality)
{
    avp_swr_handle_t swr;
    uint32_t stride = channels * (bits / 8u);
    uint32_t total = 0;
    avp_status_t status;

    avp_mem_init();
    status = avp_swr_open(&swr, src_rate, dst_rate, channels, bits, quality);
    if (status != AVP_OK) {
        return status;
    }
    for (;;) {
        uint32_t count = frames > 4096u ? 4096u : frames;
        uint32_t produced = capacity - total;
        status = avp_sample_rate_convert_interleaved(swr, count ? input : NULL, count,
                                                     output + total * stride, &produced);
        if (status != AVP_OK) {
            break;
        }
        total += produced;
        if (!count) {
            break;
        }
        frames -= count;
        input += count * stride;
    }
    avp_swr_close(swr);
    return status == AVP_OK ? (int)total : status;
}
