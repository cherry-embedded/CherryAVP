/*
 * Copyright (c) 2026, sakumisu
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#ifndef MP3_CONTAINER_H
#define MP3_CONTAINER_H

#include "container_common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t frame_count;
    uint32_t stream_bytes;   /* zero when absent */
    uint16_t encoder_delay;  /* raw LAME values in samples per channel */
    uint16_t end_padding;
    uint64_t duration_ms;    /* excludes encoder delay and end padding */
} mp3_xing_info_t;

typedef struct {
    container_common_t common;
    uint32_t id3v2_size;
    uint32_t id3v1_size;
} mp3_demux_t;

/**
 * \brief Parse the first complete MP3 frame after removing ID3 tags.
 * \param buffer First frame, including its MPEG header.
 * \param size Available bytes.
 * \param info Xing/Info metadata, written on success.
 * \return AVP_ENOENT if the tag is absent, AVP_EUNSUPPORTED if it has no frame count.
 */
avp_status_t mp3_parse_xing_info(const uint8_t *buffer, uint32_t size, mp3_xing_info_t *info);

/**
 * \brief Open and initialize the context.
 * \param demuxer Parameter demuxer.
 * \param avp_io Parameter avp_io.
 * \return Status code. See avp_status_t for details.
 */
avp_status_t mp3_demux_open(mp3_demux_t *demuxer, avp_io_t *avp_io);
/**
 * \brief Close the context and release resources.
 * \param demuxer Parameter demuxer.
 */
void mp3_demux_close(mp3_demux_t *demuxer);
/**
 * \brief Get the audio stream decoder configuration.
 * \param demuxer Parameter demuxer.
 * \param config Parameter config.
 * \return Status code. See avp_status_t for details.
 */
avp_status_t mp3_demux_get_audio_stream_config(const mp3_demux_t *demuxer,
                                               audio_codec_dec_config_t *config);
/**
 * \brief Read one packet from the stream.
 * \param demuxer Parameter demuxer.
 * \param packet Parameter packet.
 * \return Status code. See avp_status_t for details.
 */
avp_status_t mp3_demux_read_packet(mp3_demux_t *demuxer,
                                   avp_packet_t *packet);

#ifdef __cplusplus
}
#endif

#endif
