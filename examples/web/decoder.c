// SPDX-License-Identifier: Apache-2.0
#include "audio_stream_demux.h"
#include "tlsf_port.h"
#include <emscripten.h>
#include <limits.h>

typedef struct {
    const uint8_t *data;
    uint32_t size;
    uint32_t pos;
} memory_file_t;

static int memory_read(avp_io_t *io, uint8_t *dst, uint32_t size)
{
    memory_file_t *file = io->priv;
    if (size > file->size - file->pos) {
        size = file->size - file->pos;
    }
    memcpy(dst, file->data + file->pos, size);
    file->pos += size;
    return (int)size;
}

static int memory_seek(avp_io_t *io, uint32_t offset)
{
    memory_file_t *file = io->priv;
    if (offset > file->size) {
        return -1;
    }
    file->pos = offset;
    return 0;
}

static int memory_size(avp_io_t *io)
{
    return (int)((memory_file_t *)io->priv)->size;
}

EM_JS(void, emit_frame, (void *data, unsigned size, unsigned rate, unsigned channels,
                         unsigned bits, unsigned bitrate, unsigned index, double progress), {
    Module['frame'](HEAPU8.subarray(data, data + size), rate, channels, bits, bitrate, index, progress);
});

EM_JS(void, emit_stats, (unsigned frames, unsigned bytes, unsigned memory, unsigned duration,
                         double elapsed, double usage), {
    Module['stats']({frames, bytes, memory, duration, elapsed, usage});
});

int decode(const char *format, const uint8_t *data, uint32_t size, uint32_t limit)
{
    memory_file_t file = { data, size, 0 };
    avp_io_t io;
    audio_stream_demux_t demux = { 0 };
    audio_stream_demux_info_t info = { 0 };
    audio_codec_dec_handle_t decoder = NULL;
    uint32_t frames = 0, bytes = 0, duration = 0, capacity = 8192;
    double elapsed = 0;
    int result = -1;

    if (!data || !size || size > INT_MAX) {
        return -1;
    }
    avp_mem_init();
    int16_t *pcm = avp_malloc(capacity);
    avp_packet_t *packet = avp_packet_alloc(4096);
    if (!pcm || !packet) {
        goto out;
    }
    uint32_t baseline = avp_mem_free_size();
    printf("stream free memory: %u bytes\n", baseline);
    avp_io_init(&io, memory_read, NULL, memory_seek, memory_size, &file);
    avp_status_t st = audio_stream_demux_open(format, &demux, &io, &info);
    if (st != AVP_OK) {
        printf("open %s demuxer failed: %d\n", format, st);
        goto out;
    }
    printf("%s stream_offset: %u, stream_size: %u\n", format, info.stream_offset, info.stream_size);
    decoder = audio_codec_dec_open(&info.config);
    if (!decoder) {
        printf("open decoder failed\n");
        goto out;
    }
    while (!limit || frames < limit) {
        st = audio_stream_demux_read_packet(&demux, packet);
        if (st == AVP_ENOENT) {
            break;
        }
        if (st != AVP_OK) {
            printf("read packet failed at frame %u: %d\n", frames, st);
            goto out;
        }
        audio_codec_dec_in_frame_t in = { .buffer = packet->data, .size = packet->size };
        audio_codec_dec_out_frame_t frame;
        for (;;) {
            memset(&frame, 0, sizeof(frame));
            frame.buffer = pcm;
            frame.size = capacity;
            double start = emscripten_get_now();
            st = audio_codec_dec_frame(decoder, &in, &frame);
            elapsed += emscripten_get_now() - start;
            if (st != AVP_EBUFFER || frame.require_size <= capacity) {
                break;
            }
            int16_t *larger = avp_realloc(pcm, frame.require_size);
            if (!larger) {
                goto out;
            }
            pcm = larger;
            capacity = frame.require_size;
        }
        if (st != AVP_OK || frame.pcm_size > capacity) {
            printf("decode failed at frame %u: %d\n", frames, st);
            goto out;
        }
        frames++;
        bytes += frame.pcm_size;
        duration += frame.duration_ms;
        emit_frame(pcm, frame.pcm_size, frame.sample_rate, frame.channels,
                   frame.bits_per_sample, frame.bitrate, frames, (double)file.pos / size);
    }
    if (bytes) {
        double usage = duration ? elapsed * 100 / duration : 0;
        uint32_t memory = baseline - avp_mem_free_size();
        printf("decode done: %u frames, pcm write %u bytes, cost memory: %u bytes, "
               "audio duration=%u ms, audio_codec_dec_frame time=%.2f ms, cpu usage=%.2f%%\n",
               frames, bytes, memory, duration, elapsed, usage);
        emit_stats(frames, bytes, memory, duration, elapsed, usage);
        result = 0;
    }
out:
    if (decoder) {
        audio_codec_dec_close(decoder);
    }
    audio_stream_demux_close(&demux);
    if (packet) {
        avp_packet_free(packet);
    }
    if (pcm) {
        avp_free(pcm);
    }
    return result;
}
