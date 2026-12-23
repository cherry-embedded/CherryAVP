/* SPDX-License-Identifier: Apache-2.0 */
#include "mp3_container.h"

int main(void)
{
    /* MPEG-1 Layer III, stereo, 128 kbps, 44100 Hz, no CRC. */
    uint8_t frame[417] = { 0xff, 0xfb, 0x90, 0x00 };
    mp3_xing_info_t info;
    uint8_t *tag = frame + 36;

    if (mp3_parse_xing_info(frame, sizeof(frame), &info) != AVP_ENOENT) {
        return 1;
    }
    memcpy(tag, "Xing", 4);
    tag[7] = 15;
    tag[11] = 100;
    uint8_t *extension = tag + 120;
    memcpy(extension, "LAME", 4);
    /* Two 12-bit fields: 576 samples of delay and 576 of padding. */
    extension[21] = 0x24;
    extension[22] = 0x02;
    extension[23] = 0x40;
    if (mp3_parse_xing_info(frame, sizeof(frame), &info) != AVP_OK ||
        info.encoder_delay != 576 || info.end_padding != 576 ||
        info.frame_count != 100 || info.duration_ms != 2586) {
        return 2;
    }
    for (uint32_t size = 0; size < sizeof(frame); size++) {
        if (mp3_parse_xing_info(frame, size, &info) == AVP_OK) {
            return 3;
        }
    }
    memcpy(tag, "Info", 4);
    tag[7] = 1;
    if (mp3_parse_xing_info(frame, sizeof(frame), &info) != AVP_OK || info.duration_ms != 2612) {
        return 4;
    }
    tag[7] = 0;
    if (mp3_parse_xing_info(frame, sizeof(frame), &info) != AVP_EUNSUPPORTED) {
        return 5;
    }
    /* CRC protection does not move the Xing/Info marker. */
    frame[1] = 0xfa;
    tag[7] = 1;
    if (mp3_parse_xing_info(frame, sizeof(frame), &info) != AVP_OK || info.duration_ms != 2612) {
        return 6;
    }
    memcpy(tag, "Xing", 4);
    tag[7] = 15;
    if (mp3_parse_xing_info(frame, sizeof(frame), &info) != AVP_OK ||
        info.encoder_delay != 576 || info.end_padding != 576 || info.duration_ms != 2586) {
        return 7;
    }
    puts("MP3 Xing/Info checks passed");
    return 0;
}
