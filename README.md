**English | [简体中文](README_zh.md)**

<h1 align="center" style="margin: 30px 0 30px; font-weight: bold;">CherryAVP</h1>
<p align="center">
	<a href="https://github.com/cherry-embedded/CherryAVP/releases"><img src="https://img.shields.io/github/release/cherry-embedded/CherryAVP.svg"></a>
	<a href="https://github.com/cherry-embedded/CherryAVP/blob/master/LICENSE"><img src="https://img.shields.io/github/license/cherry-embedded/CherryAVP.svg?style=flat-square"></a>
	<a href="https://github.com/cherry-embedded/CherryAVP/actions/workflows/build.yml"><img src="https://github.com/cherry-embedded/CherryAVP/actions/workflows/build.yml/badge.svg"> </a>
</p>

CherryAVP is a tiny and beautiful, low-memory and high-performance audio and video processing library designed for MCUs.

## Reasons for doing this project

- Most chip companies use open‑source libraries, but they do not open‑source their own modifications or additions. I don't understand this—it's just like toolchain vendors who keep their DSP instructions proprietary.
- There is no unified framework or API, so switching to a different chip requires re‑adaptation of the entire codebase.
- The sources of the open‑source libraries used are often disorganised(we only rely on official libraries with specific commit hashes).
- I want to use it.

## Features

- Support audio codec
- Support video codec
- Support Multiple audio front-end algorithms
- Support Multiple audio effects algorithms
- Support sample-rate, channel, bit-depth, data weaver conversion
- Support Audio Feature Extraction
- Support Image crop and scale

## Encoders

### Audio Encoding

#### ADPCM

- Supports WAV IMA ADPCM block encoding with configurable block size
- Input: 16-bit signed interleaved PCM
- Sample rates: all sample rates
- Channels: [1, 8]
- Output: 4-bit IMA ADPCM

#### ALAC

- Lossless ALAC encoder based on **apple-alac**
- Supports 1–4096 samples per channel per frame and ALAC magic cookie export
- Input: 16-bit signed interleaved PCM
- Sample rates: all sample rates
- Channels: [1, 2]
- Output: raw ALAC packets without CAF or M4A framing

#### AMR

- AMR-NB encoder based on **opencore-amr**
- Supports DTX and 20 ms frames (160 samples)
- Input: 16-bit signed mono PCM
- Sample rates (Hz): `8000`
- Channels: 1
- Bitrates (kbps): `4.75 / 5.15 / 5.90 / 6.70 / 7.40 / 7.95 / 10.2 / 12.2`
- Output: AMR-NB frames with ToC, without the AMR file header

#### FLAC

- Lossless FLAC encoder based on **xiph-flac**
- Supports streaming encoding with compression levels 0–8
- Input: 16-bit signed interleaved PCM
- Sample rates (Hz): 1–65535 or 65540–655350 in steps of 10
- Channels: [1, 8]
- Output: FLAC audio stream

#### G711

- Supports G711A (A-law) and G711U (μ-law) encoding
- Input: 16-bit signed interleaved PCM
- Sample rates: all sample rates, typically `8000` Hz
- Channels: [1, 255]
- Output: 8-bit companded G.711 data

#### G722

- Supports G.722 ADPCM encoding with optional 6-bit and 7-bit packing
- Input: 16-bit signed mono PCM
- Sample rates (Hz): `8000 / 16000`
- Channels: 1
- Bitrates (kbps): `48 / 56 / 64`
- Output: 6 / 7 / 8-bit ADPCM codes

#### Opus

- Opus encoder based on **xiph-opus**
- Supports audio, VoIP and low-delay modes
- Supports CBR, VBR, DTX and in-band FEC
- Input: 16-bit signed interleaved PCM
- Sample rates (Hz): `8000 / 12000 / 16000 / 24000 / 48000`
- Channels: [1, 2]
- Output: raw Opus packets without Ogg framing

#### Vorbis

- Vorbis encoder based on **xiph-vorbis** and **xiph-ogg**
- Supports streaming VBR encoding with quality settings from -0.1 to 1.0
- Input: 16-bit signed interleaved PCM
- Sample rates (Hz): 8000–192000
- Channels: [1, 2]
- Output: Ogg Vorbis audio stream

### Video Encoding

#### MJPEG

We suggest to use Hardware-based MJPEG encoder.

#### H264

We suggest to use Hardware-based H264 encoder.

### Container Muxing

#### WAV

#### M4A

#### OGG

#### AVI

#### MP4

## Decoders

- Supports parsing file format from containers, extracting audio stream offsets and total lengths, and automatically configuring decoder parameters; see the `audio_stream_demux_open` APIs
- Supports frame-based decoding; the input must be a complete audio frame. See the `audio_codec_stream_dec_frame` APIs

> - Raw Opus, Vorbis and no adts AAC cannot identify complete frames, so a complete frame must be provided when using `audio_codec_stream_dec_frame`

### Audio Decoding

#### ADPCM

- Supports IMA ADPCM block PCM decoding
- Input bit depth: 4-bit ADPCM
- Sample rates: all sample rates
- Channels: [1, 8]
- Output: 16-bit signed interleaved PCM

#### ALAC

- Supports ALAC (Apple Lossless) PCM decoding
- ALAC decoder based on **apple-alac**
- Supports ALAC audio in CAF and M4A/MP4 containers
- Reads the ALAC magic cookie and automatically configures frame length, sample rate, channels, and bit depth
- Input bit depth: 16 / 20 / 24 / 32-bit
- Channels: [1, 8]
- Output: 16-bit signed interleaved PCM

#### AAC

- Supports AAC with or without ADTS headers
- AAC PCM decoder based on **opencore-aac**
- Sample rates (Hz): `96000 / 88200 / 64000 / 48000 / 44100 / 32000 / 24000 / 22050 / 16000 / 12000 / 11025 / 8000 / 7350`
- Channels: [1, 2]
- Output: 16-bit signed interleaved PCM

#### AMR

- Supports AMR-NB / AMR-WB file format parsing
- AMR-NB / AMR-WB PCM decoder based on **opencore-amr**
- Sample rates (Hz): AMR-NB `8000`, AMR-WB `16000`
- Channels: 1
- Output: 16-bit signed mono PCM

#### FLAC

- Supports FLAC file format parsing
- FLAC PCM decoder based on **xiph-flac**
- Sample rates (Hz): `8000 / 16000 / 22050 / 24000 / 32000 / 44100 / 48000 / 88200 / 96000 / 176400 / 192000`
- Channels: [1, 8]
- Input bit depth: 8 / 12 / 16 / 20 / 24-bit
- Output: 16-bit signed interleaved PCM

#### G711

- G711A (A-law) and G711U (u-law) PCM decoders
- Input bit depth: 8-bit companded G711
- Sample rates: all sample rates
- Channels: [1, 255]
- Output: 16-bit signed interleaved PCM

#### G722

- Supports G.722 ADPCM PCM decoding
- Input bit depth: 6 / 7 / 8-bit ADPCM codes
- Sample rates: `16000` Hz wideband PCM output, `8000` Hz low-band output
- Channels: 1
- Output: 16-bit signed mono PCM

#### MP3

- Supports MP3 file format parsing
- MP3 PCM decoder based on **minimp3** or **opencore-mp3**
- Sample rates (Hz): MPEG 1: `44100 / 48000 / 32000`; MPEG 2: `22050 / 24000 / 16000`; MPEG 2.5: `11025 / 12000 / 8000`
- Channels: [1, 2]
- Output: 16-bit signed interleaved PCM
- With `CONFIG_CHERRYAVP_MP3`, call `mp3_parse_xing_info` on the complete first audio frame after ID3 removal. Duration uses the Xing/Info frame count and recognized LAME/Lavc delay and padding. Streams without this information require a separate duration calculation.

#### Opus

- Enable both the **xiph-opus** PCM16 encoder and decoder with `set(CONFIG_CHERRYAVP_OPUS 1)`.
- Call `opus_pcm_encode_frame(encoder, &enc_in, &enc_out)` with interleaved PCM16 in `enc_in.buffer` and the sample count per channel in `enc_in.samples_per_channel`. Set `enc_out.buffer` and its byte capacity `enc_out.size`. The encoder writes the packet length in bytes to `enc_out.packet_size` (zero on failure). Frame durations of 2.5, 5, 10, 20, 40 and 60 ms are supported. At 16 kHz, 60 ms means 960 samples per channel. The output is one raw Opus packet, without Ogg framing.
- See [opus_loopback_demo.c](examples/opus_loopback_demo.c) for reset, buffer checks and round trips.
- Sample rates: `8000 / 12000 / 16000 / 24000 / 48000`
- Channels: [1, 2]
- Output: 16-bit signed interleaved PCM

#### Vorbis

- Vorbis PCM decoder based on **xiph-vorbis**
- Sample rates (Hz): `8000 / 11025 / 12000 / 16000 / 22050 / 24000 / 32000 / 44100 / 48000`
- Channels: [1, 2]
- Output: 16-bit signed interleaved PCM

### Video Decoding

#### MJPEG

We suggest to use Hardware-based MJPEG decoder.

#### H264

We suggest to use Hardware-based H264 decoder.

### Container Demuxing

#### WAV

- Supports WAV file format parsing
- Supports PCM, IMA ADPCM, G711A, G711U, and G.722

#### OGG

- Supports Ogg Opus file format parsing: `OpusHead` and `OpusTags`
- Supports Ogg Vorbis file format parsing: the three header packets, `identification`, `comment`, and `setup`
- Automatically combine the segments into complete frame based on the segment tables.

#### M4A

- Supports M4A box parsing
- Automatically parses the AAC configuration from the `mp4a` and `esds` boxes
- Automatically parses the ALAC magic cookie from the `alac` box

#### CAF

- Supports CAF file header and chunk parsing
- Automatically extracts the ALAC stream offset, stream size, and decoder configuration

#### AVI

- Supports AVI file format parsing
- Uses peek/pop to extract complete frames

#### MP4

- Supports MP4 box parsing with MJPEG video and AAC audio tracks
- Uses peek/pop to extract complete frames

## Audio Front-End Algorithms

### 3A Algorithm based on WebRTC

- Input / output: 16-bit signed mono PCM
- Sample rates: `8000 / 16000 / 32000` Hz
- Frame duration: fixed `10 ms`, or `sample_rate * AVP_AFE_3A_FRAME_MS / 1000` samples
- Processing model: single-instance mono processing; `near_in`, `far_in`, and `near_out` must use the same sample rate and frame length
- Processing order: split -> HPF -> AGC Analyze -> NS Analyze -> AEC -> NS Process -> VAD -> AGC Process -> merge

Implemented features:

- High-pass filter (HPF): removes DC offset and low-frequency noise
- Acoustic echo cancellation (AEC): WebRTC AEC2 or AECM with far-end reference input and stream delay

> - AEC2 only: echo status, metrics, delay logging, drift/skew compensation, extended filter, delay agnostic mode, and next generation AEC

- Noise suppression (NS): based on WebRTC NS or NSX, with mild / medium / aggressive policies

> - NS observation data: prior speech probability and noise estimate getters

- Automatic gain control (AGC): based on WebRTC legacy AGC, with fixed digital, adaptive digital, and adaptive analog modes

> - AGC configuration: target level, compression gain, limiter, analog level input / output, and saturation warning

- Voice activity detection (VAD): based on WebRTC VAD, with normal / low bitrate / aggressive / very aggressive modes
- 32 kHz band splitting: 32 kHz input is split into two 16 kHz bands; the low band is used by AEC / NS / AGC / VAD and then merged back to full-band output
- Support Runtime control: AEC / NS / AGC / VAD / HPF can be enabled or disabled, and AEC, NS, AGC, and VAD parameters can be updated at runtime

### Automatic level control (ALC)
### Dynamic range control (DRC)
### Howling suppression

## Audio Effects Algorithms

### Filter

Supports low-pass, high-pass, band-pass, band-stop / notch, all-pass, peaking,
low-shelf, and high-shelf filters.

### Compressor (Compressor)

### Equalizer (EQ)

### Limiter (Limiter)

### Mixer (Mixer)

### Reverb (Reverb)

### Time and pitch modification (Sonic)

### Volume control (Volume Control)

## Audio Feature Extraction

- Support MFCC (split frame -> window -> FFT -> energy -> mel filterbank -> log -> DCT)
- Support BFCC (split frame -> window -> FFT -> energy -> Bark filterbank -> log -> DCT)

## How to use

### Use the Web UI

1. Sign in to GitHub, open [GitHub Actions](https://github.com/cherry-embedded/CherryAVP/actions/workflows/build.yml), select a successful build, and download `CherryAVP-Web` from **Artifacts**.
2. Extract the archive and open `CherryAVP.html` directly in your browser.
3. The **Decoder** tab automatically decodes a built-in test signal. To use your own audio, drag a file onto the page and click **Decode**.

The Web UI supports audio encoding and decoding, resampling, 3A processing, and audio feature extraction. All processing runs locally in your browser and works offline.

To build or host the Web UI yourself, see the [Web UI build instructions](examples/web/README.md).

### Run all examples

Run with the following command to test all cases.

```
./scripts/test_examples.sh
```

## Third-Party Libraries Used

| Name | Purpose | Source |
| --- | --- | --- |
| minimp3 | MP3 decoding | https://github.com/lieff/minimp3/tree/7b590fdcfa5a79c033e76eacc05d0c3e4c79f536 |
| xiph-flac | FLAC encoding and decoding | https://android.googlesource.com/platform/external/flac https://github.com/xiph/flac/tree/1.5.0 |
| xiph-opus | Opus encoding and decoding | https://android.googlesource.com/platform/external/libopus https://github.com/xiph/opus/tree/v1.6.1 |
| xiph-ogg | Ogg bitstream/container | https://android.googlesource.com/platform/external/libogg https://github.com/xiph/ogg/tree/v1.3.6 |
| xiph-vorbis | Vorbis encoding and decoding | https://android.googlesource.com/platform/external/libvorbis https://github.com/xiph/vorbis/tree/v1.3.7 |
| opencore-aac | AAC decoding | https://android.googlesource.com/platform/external/opencore/+/61bf9af643abf0011dcf82ae8a436aeb7e8aae97 |
| opencore-amr | AMR-NB encoding and decoding, AMR-WB decoding | https://android.googlesource.com/platform/external/opencore/+/61bf9af643abf0011dcf82ae8a436aeb7e8aae97 https://sourceforge.net/p/opencore-amr/code/ci/master/tree/ |
| opencore-mp3 | MP3 decoding | https://android.googlesource.com/platform/external/opencore/+/61bf9af643abf0011dcf82ae8a436aeb7e8aae97 |
| opencore-sbc | SBC decoding | https://android.googlesource.com/platform/external/opencore/+/61bf9af643abf0011dcf82ae8a436aeb7e8aae97 |
| android-aac | AAC encoding | https://cs.android.com/android/platform/superproject/+/android-latest-release:external/aac/xhe-aac/aacfastenc/src/ |
| android-sbc | SBC encoding and decoding | https://cs.android.com/android/platform/superproject/+/android-latest-release:packages/modules/Bluetooth/system/embdrv/sbc/ https://github.com/nxp-upstream/libsbc |
| android-lc3 | LC3 encoding and decoding | https://android.googlesource.com/platform/external/liblc3/|
| apple-alac | ALAC encoding and decoding | https://android.googlesource.com/platform/external/alac/+/3502769fc9053ae2acca2663da1a25f4982023bb |
| webrtc | AEC2/AECM/NS/NSX/AGC/VAD | https://webrtc.googlesource.com/src/webrtc/+/e00dfb9675737cba8fc74efde80c11043cb57089 |
| xiph-speexdsp 1.2.1 | Audio resampling | https://github.com/xiph/speexdsp/tree/1b28a0f61bc31162979e1f26f3981fc3637095c8 |
| athena-signal | AEC/NS/AGC/VAD/DOA/MVDR/GSC | https://github.com/athena-team/athena-signal/tree/master/athena_signal/kernels |
| kissfft | FFT | https://github.com/mborgerding/kissfft/commit/7bce4153c6bc8aba2db0e889e576f9d00505cbe1 |
| sonic | sonic | https://github.com/waywardgeek/sonic |
