// SPDX-License-Identifier: Apache-2.0
#include "avp_afe_3a.h"
#include "tlsf_port.h"

/* Match afe_3a_demo defaults. Return the voice frame count or a negative error. */
int afe_process(const int16_t *near_pcm, const int16_t *far_pcm, int16_t *out,
                uint32_t frames, uint32_t far_frames, uint32_t rate,
                int aec, int ns, int agc, int delay_ms)
{
    avp_afe_3a_config_t config = {
        .sample_rate = rate,
        .enable_aec = aec,
        .enable_ns = ns,
        .enable_agc = agc,
        .enable_vad = 1,
        .aec_nlp_mode = AVP_AFE_3A_AEC_NLP_MODERATE,
        .ns_policy = AVP_AFE_3A_NS_POLICY_MEDIUM,
        .agc_mode = AVP_AFE_3A_AGC_MODE_ADAPTIVE_DIGITAL,
        .agc_config = { .target_level_dbfs = 3, .compression_gain_db = 9, .limiter_enable = 1 },
        .vad_mode = AVP_AFE_3A_VAD_MODE_LOW_BITRATE,
        .stream_delay_ms = delay_ms,
    };
    avp_afe_3a_t *afe = NULL;
    int voice = 0;

    avp_mem_init();
    if (avp_afe_3a_open(&config, &afe) != AVP_OK) {
        return -1;
    }
    uint32_t samples = avp_afe_3a_get_frame_samples(afe);
    for (uint32_t i = 0; i < frames; ++i) {
        uint32_t offset = i * samples;
        const int16_t *ref = i < far_frames ? far_pcm + offset : NULL;
        int vad;
        if (avp_afe_3a_process(afe, near_pcm + offset, ref, out + offset, &vad) != AVP_OK) {
            voice = -1;
            break;
        }
        voice += vad > 0;
    }
    avp_afe_3a_close(afe);
    return voice;
}
