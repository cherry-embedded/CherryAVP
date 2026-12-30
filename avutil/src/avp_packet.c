/*
 * Copyright (c) 2026, sakumisu
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include "avp_packet.h"

#ifndef CONFIG_CHERRYAVP_PACKET_ALIGNMENT
#define CONFIG_CHERRYAVP_PACKET_ALIGNMENT 64u
#endif

#define AVP_PACKET_ALIGN_MASK    (CONFIG_CHERRYAVP_PACKET_ALIGNMENT - 1u)
#define AVP_PACKET_CAPACITY_UNIT 1024u

#if !CONFIG_CHERRYAVP_PACKET_ALIGNMENT || (CONFIG_CHERRYAVP_PACKET_ALIGNMENT & AVP_PACKET_ALIGN_MASK)
#error "Packet alignment must be a power of two"
#endif

avp_status_t avp_packet_expand(avp_packet_t *packet, uint32_t capacity)
{
    uint8_t *buffer;

    if (packet == NULL || capacity == 0u) {
        return AVP_EINVAL;
    }
    if (capacity <= packet->capacity && packet->buf != NULL) {
        return AVP_OK;
    }
    if (capacity > INT32_MAX) {
        return AVP_ERANGE;
    }

    buffer = (uint8_t *)avp_realloc(packet->buf, capacity + AVP_PACKET_ALIGN_MASK);
    if (buffer == NULL) {
        return AVP_ENOMEM;
    }
    packet->padding = (uint32_t)(-(uintptr_t)buffer & AVP_PACKET_ALIGN_MASK);
    packet->buf = buffer;
    packet->capacity = capacity;
    packet->buf_size = 0u;
    packet->data = NULL;
    return AVP_OK;
}

avp_packet_t *avp_packet_alloc(uint32_t capacity)
{
    avp_packet_t *packet;

    if (capacity == 0u || capacity % AVP_PACKET_CAPACITY_UNIT != 0u) {
        return NULL;
    }
    packet = (avp_packet_t *)avp_calloc(1u, sizeof(*packet));
    if (packet == NULL) {
        return NULL;
    }
    if (avp_packet_expand(packet, capacity) != AVP_OK) {
        avp_free(packet);
        return NULL;
    }
    return packet;
}

/* Preserve a partial packet before the next block replaces its input bytes. */
static avp_status_t avp_packet_reserve(avp_packet_t *packet, uint32_t size)
{
    if (size > packet->scratch_capacity) {
        uint8_t *scratch;
        /* Remember which buffer owns the payload before realloc can move scratch. */
        bool in_scratch = packet->data == packet->scratch;

        scratch = (uint8_t *)avp_realloc(packet->scratch, size);
        if (scratch == NULL) {
            return AVP_ENOMEM;
        }
        packet->scratch = scratch;
        packet->scratch_capacity = size;
        if (in_scratch) {
            packet->data = scratch;
        }
    }
    /* Copy the existing bytes only when switching to scratch. Subsequent
     * appends reuse the prefix that realloc preserves.
     */
    if (packet->size != 0u && packet->data != packet->scratch) {
        memcpy(packet->scratch, packet->data, packet->size);
    }
    packet->data = packet->scratch;
    return AVP_OK;
}

static avp_status_t avp_packet_fill(avp_packet_t *packet, avp_io_t *io, uint32_t offset)
{
    uint32_t start;
    int ret;

    /* A hit in the valid part of this stream's block needs no seek or read.
     * The last block may contain fewer than capacity bytes.
     */
    if (packet->io == io && offset >= packet->buf_offset &&
        offset - packet->buf_offset < packet->buf_size) {
        return AVP_OK;
    }

    /* Round the file offset down to the block boundary. For sequential
     * refills the stream is already positioned at the next block.
     */
    start = offset - offset % packet->capacity;
    if (packet->io != io || packet->buf_size == 0u ||
        start != packet->buf_offset + packet->buf_size) {
        if (avp_io_seek(io, start) != AVP_OK) {
            return AVP_IO;
        }
    }

    /* Invalidate the old block before overwriting it. Keep buf as the
     * allocation base and skip padding to align the read destination.
     */
    packet->buf_size = 0u;
    ret = io->read(io, packet->buf + packet->padding, packet->capacity);
    if (ret < 0 || (uint32_t)ret > packet->capacity) {
        return AVP_IO;
    }

    /* A short read is usable as long as it includes the requested byte. */
    if ((uint32_t)ret <= offset - start) {
        return AVP_ENOENT;
    }

    packet->io = io;
    packet->buf_offset = start;
    packet->buf_size = (uint32_t)ret;
    return AVP_OK;
}

/*
 * Read size bytes starting at the absolute stream offset.
 *
 * With dst == NULL, append to packet->data. avp_packet_read() first clears
 * the payload, while avp_packet_append() keeps it. A demuxer can therefore
 * read a frame header, parse its length and append the body from the same
 * input block without a second I/O request or a payload copy.
 *
 * With dst != NULL, copy to the caller's buffer. For example, an Ogg packet
 * may continue on another page. Read the page header into dst without
 * including it in the packet being assembled.
 *
 * For a 417-byte frame at offset 3900 with 4096-byte blocks, the first
 * 196 bytes fit in the current block. Before refilling at offset 4096,
 * save those bytes in scratch, then append the remaining 221 bytes.
 */
avp_status_t avp_packet_copy(avp_packet_t *packet, avp_io_t *io, uint32_t offset,
                             uint8_t *dst, uint32_t size)
{
    avp_status_t st;

    if (packet == NULL || io == NULL || io->read == NULL || packet->buf == NULL) {
        return AVP_EINVAL;
    }

    while (size != 0u) {
        uint32_t pos;
        uint32_t count;

        /* Preserve a nonempty payload before fill can replace its bytes.
         * The conditions below select scratch in these cases, in order.
         *  1. A separate read into dst may replace the input block.
         *  2. The payload is already in scratch and may need more space.
         *  3. Its prefix precedes this block, e.g. a split FLAC header.
         *  4. The next bytes are not contiguous with the payload in the file.
         *  5. The requested offset lies outside the valid input bytes.
         */
        if (packet->size != 0u &&
            (dst != NULL || packet->data == packet->scratch ||
             packet->offset < packet->buf_offset || offset != packet->offset + packet->size ||
             offset - packet->buf_offset >= packet->buf_size)) {
            /* Only an append needs space for the remaining input bytes.
             * A read into dst preserves just the existing payload.
             */
            st = avp_packet_reserve(packet, packet->size + (dst == NULL ? size : 0u));
            if (st != AVP_OK) {
                return st;
            }
        }

        st = avp_packet_fill(packet, io, offset);
        if (st != AVP_OK) {
            return st;
        }

        /* offset - buf_offset is the byte index within the file block.
         * Limit this iteration to the valid bytes left in that block.
         * Add padding only when indexing the allocation in memory.
         */
        count = MIN(size, packet->buf_size - (offset - packet->buf_offset));
        pos = packet->padding + (offset - packet->buf_offset);
        if (dst != NULL) {
            memcpy(dst, packet->buf + pos, count);
            dst += count;
        } else {
            /* The first fragment can point directly into the aligned input block. */
            if (packet->size == 0u) {
                packet->offset = offset;
                packet->data = packet->buf + pos;
            }
            /* For contiguous bytes in the same block, growing size is enough.
             * Only a payload assembled in scratch needs an explicit copy.
             */
            if (packet->data == packet->scratch) {
                memcpy(packet->data + packet->size, packet->buf + pos, count);
            }
            packet->size += count;
        }
        /* Advance the file position by the bytes consumed in this iteration.
         * Any remainder starts in the next block.
         */
        offset += count;
        size -= count;
    }
    return AVP_OK;
}

avp_status_t avp_packet_append(avp_packet_t *packet, avp_io_t *io, uint32_t offset, uint32_t size)
{
    return avp_packet_copy(packet, io, offset, NULL, size);
}

avp_status_t avp_packet_read(avp_packet_t *packet, avp_io_t *io, uint32_t offset, uint32_t size)
{
    if (packet == NULL) {
        return AVP_EINVAL;
    }
    packet->size = 0u;
    packet->data = NULL;
    return avp_packet_append(packet, io, offset, size);
}

void avp_packet_free(avp_packet_t *packet)
{
    if (packet == NULL) {
        return;
    }
    avp_free(packet->scratch);
    avp_free(packet->buf);
    avp_free(packet);
}
