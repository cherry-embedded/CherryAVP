/*
 * Copyright (c) 2026, sakumisu
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#ifndef AVP_PACKET_H
#define AVP_PACKET_H

#include "avp_common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    AVP_PACKET_TYPE_UNKNOWN = 0,
    AVP_PACKET_TYPE_VIDEO = 1,
    AVP_PACKET_TYPE_AUDIO = 2
} avp_packet_type_t;

typedef struct {
    avp_packet_type_t type;
    uint8_t *buf;  /* Allocation base. Input starts at buf + padding. */
    uint8_t *data; /* Valid until the next read, resize or free. */
    uint32_t size;
    uint32_t capacity;
    uint32_t offset;
    uint32_t index;
    bool eof;

    uint32_t padding;
    uint8_t *scratch;
    uint32_t scratch_capacity;
    avp_io_t *io;
    uint32_t buf_offset;
    uint32_t buf_size;
} avp_packet_t;

/**
 * \brief Allocate a packet and its aligned input buffer.
 * Reuse one packet per input stream. Each refill requests capacity bytes.
 * \param capacity Input block size in bytes. Must be a positive multiple of 1024.
 * \return Packet pointer or NULL on invalid capacity or allocation failure.
 */
avp_packet_t *avp_packet_alloc(uint32_t capacity);

/**
 * \brief Increase the input buffer capacity if needed.
 * Growing the buffer invalidates the cached block and clears packet->data.
 * \param packet Packet to resize.
 * \param capacity Minimum buffer capacity in bytes, excluding alignment padding.
 * \return Status code. See avp_status_t for details.
 */
avp_status_t avp_packet_expand(avp_packet_t *packet, uint32_t capacity);

/**
 * \brief Replace the packet payload with bytes from the input stream.
 * On success, packet->data and packet->size describe the requested bytes.
 * The payload may span multiple input blocks.
 * \param packet Packet that receives the payload.
 * \param io Seekable input stream.
 * \param offset Absolute byte offset in the stream.
 * \param size Number of bytes to read.
 * \return AVP_OK on success, AVP_ENOENT if the stream ends early, or another avp_status_t error.
 */
avp_status_t avp_packet_read(avp_packet_t *packet, avp_io_t *io, uint32_t offset, uint32_t size);

/**
 * \brief Append bytes from the input stream to the current payload.
 * The payload may move to scratch storage. Use packet->data after the call.
 * \param packet Packet whose payload is extended.
 * \param io Seekable input stream.
 * \param offset Absolute byte offset of the first byte to append.
 * \param size Number of bytes to append.
 * \return AVP_OK on success, AVP_ENOENT if the stream ends early, or another avp_status_t error.
 */
avp_status_t avp_packet_append(avp_packet_t *packet, avp_io_t *io, uint32_t offset, uint32_t size);

/**
 * \brief Copy bytes from the input stream using the packet input buffer.
 * With a destination buffer, the current payload and its size are preserved,
 * but packet->data may change.
 * \param packet Packet that supplies the input buffer.
 * \param io Seekable input stream.
 * \param offset Absolute byte offset in the stream.
 * \param dst Destination buffer of at least size bytes, or NULL to append to the packet.
 * \param size Number of bytes to copy.
 * \return AVP_OK on success, AVP_ENOENT if the stream ends early, or another avp_status_t error.
 */
avp_status_t avp_packet_copy(avp_packet_t *packet, avp_io_t *io, uint32_t offset, uint8_t *dst, uint32_t size);

/**
 * \brief Release the packet, its input buffer and any scratch storage.
 * \param packet Packet returned by avp_packet_alloc(), or NULL.
 */
void avp_packet_free(avp_packet_t *packet);

#ifdef __cplusplus
}
#endif

#endif
