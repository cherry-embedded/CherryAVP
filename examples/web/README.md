# CherryAVP Audio Codec Playground

Build from this directory with Emscripten, CMake and Python 3 available on PATH.

```sh
emcmake cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

Open **build/CherryAVP.html** directly, or serve the multi-file build locally.

```sh
python3 -m http.server 8741 --bind 127.0.0.1 --directory build
```

Visit http://127.0.0.1:8741/ for the multi-file version. For static hosting, copy
index.html, logo.jpg, style.css, samples.js, app.js, worker.js, cherryavp_web.js and cherryavp_web.wasm
from build. Serve WASM with the application/wasm MIME type.

The page initially decodes a generated 12-second WAV sweep. Drop a local file,
select a format if the extension is ambiguous, and click Decode. Auto uses the
file extension. Blank or zero frames processes the whole file. Frame logs retain
the last 200 lines. EQ and Mixer are reserved for future modules.

A dedicated worker runs CherryAVP on each decode. Input is limited to 128 MiB,
output to 256 MiB of signed 16-bit interleaved PCM. Keep files smaller on
memory-constrained devices. Playback uses a WAV wrapper around the decoded PCM.
Files stay in the browser.

As in audio_codec_decode_stream_demo.c, memory cost measures the TLSF free-space delta
after packet and initial PCM allocation and before cleanup. It excludes browser
buffers. Duration sums integer frame durations. CPU usage divides elapsed time
inside audio_codec_dec_frame by that duration. Browser timing precision and
scheduling affect the result, especially for short files.

## Resampler

Open **Resampler** (`#resampler`) and drop a headerless interleaved PCM file
(`.pcm` or `.raw`). Enter the input sample rate, channels and bit depth.
Alternatively, select **Send to resampler** in Decoder to reuse its PCM and
lock those parameters. Set any combination of output sample rate, channels
and bit depth. Blank fields keep the source values.

The worker calls CherryAVP's interleaved converters. Sample-rate changes use
one SpeexDSP stream with quality 0–10 (default 4), including a final drain.
The resampler uses PCM16 internally. Bit-depth and channel conversions alone
preserve the source precision until the requested output conversion. Mono
mixes all channels equally. Expanding mono duplicates it across channels.

Preview the WAV, download raw PCM or WAV, or select **Send to encoder**.
Browser playback depends on support for the output format. Each PCM buffer
is limited to 256 MiB. Conversion time excludes WASM startup and downloads.

## Encoder

Open **Encoder** (`#encoder`) and select or drop a headerless `.pcm` or `.raw`
file. Enter its sample rate in Hz, channel count and bit depth. Channels must
be interleaved. For WAV and compressed files, open **Decoder**, decode the
file, then click **Send to encoder**. **Use decoded audio** also imports the
Decoder output. Both paths retain the Decoder frame limit and automatically
fill and lock the PCM parameters. Encoding preserves sample rate and channels.

The native encoder takes signed PCM16. Unsigned 8-bit input is centered and
scaled to 16 bits. Signed little-endian 16-bit input is passed through.
Packed signed little-endian 24-bit and 32-bit integer input is truncated to
its upper 16 bits. FLAC verifies this PCM16 data, so lower bits are lost.
Floating-point and planar PCM are unsupported.

Select **All** to test all encoders with the same PCM. This example accepts
mono or stereo up to 65535 Hz, with additional restrictions below.

| Codec | Input | Download |
| --- | --- | --- |
| G.711 A-law, G.711 μ-law, IMA ADPCM | Mono or stereo | WAV |
| G.722 | 16000 Hz mono | WAV |
| FLAC | Mono or stereo | FLAC |
| Opus | 8000, 12000, 16000, 24000 or 48000 Hz | Ogg |

**Encode** runs the native stream example in a worker with in-memory files.
Unsupported combinations are skipped. Encoding time includes file I/O and
container writing, excluding WASM startup, bit-depth conversion and decoding.
Average bitrate includes the container. The batch limit is 256 MiB of
aggregate PCM16 across supported codecs.

Each output is decoded again with CherryAVP. The check verifies the sample rate,
channel count and expected PCM length including any padding. FLAC also requires
byte-for-byte equality with the PCM16 input. Use the play button to hear the
decoded result. Lossy formats may include encoder delay or final block padding.
These checks do not score audio quality.

## AFE 3A

Open **AFE 3A** (`#afe`) and click **Run 3A**. The six-second 16 kHz demo
mixes speech, noise and delayed copies of the playback reference. Listen to
the microphone input and output, then toggle echo cancellation (AEC), noise
suppression (NS) or automatic gain control (AGC) and run again. Download
the output as raw PCM or WAV.

To test recordings, open or drop each file on its own row. The first
import clears both demo signals. Use headerless mono signed 16-bit
little-endian PCM at the same rate (8, 16 or 32 kHz), up to 128 MiB per
file. AEC requires a playback reference. Set the stream delay from 0 to
500 ms. With AEC off, AGC can still use a supplied reference.

The worker uses CherryAVP's floating-point AEC, fixed-point NSX and
adaptive digital AGC with the defaults from afe_3a_demo.c. It processes
complete 10 ms microphone frames and bypasses AEC after the last complete
reference frame. Voice frames count positive VAD decisions. Processing
time includes AFE initialization and cleanup, excluding WASM startup,
file loading, correlation analysis and WAV packaging. CPU time is the
elapsed time of the WebAssembly call. CPU usage divides that time by the
processed audio duration. Both are browser estimates, sensitive to scheduling
and WebAssembly compilation, and do not measure system-wide CPU utilization.

The demo keeps separate clean speech and echo tracks. For imported audio,
open **Correlation references** to supply either or both isolated tracks.
Use mono S16LE PCM aligned to the microphone, with the same length and rate.
The playback reference drives the canceller and the isolated echo describes
the echo at the microphone. Only the latter is used for echo correlation.

A separate probe estimates the pipeline delay after startup. The worker
aligns the output and computes signed Pearson correlations over complete
10 ms frames above −30 dB relative to each supplied track's peak frame power.
With both tracks present, only overlapping active frames count. AEC scoring
stops when the playback reference ends. A dash indicates a missing track
or insufficient signal. Near-end correlation close to 1 indicates waveform
similarity. Echo correlation close to 0 indicates low linear correlation,
not a direct measurement of echo attenuation.

## MFCC and BFCC

Open **Audio Feature Extraction** (`#features`) and choose MFCC or BFCC
under **Algorithm**. Drop an audio file directly onto the page or choose
**Use decoded audio** to reuse the current Decoder output, including any
frame limit. The first visit uses the available Decoder output or the test
signal. Each page keeps its own selection while navigating between pages.
Changing algorithms reuses the feature page's PCM.

The worker averages channels to mono at the source rate
(8–192 kHz) and processes all complete windows without padding. The upper
band edge is capped at half the sample rate.

| Mode | Window | Hop | Filters | Band | Coefficients |
| --- | --- | --- | --- | --- | --- |
| MFCC | 30 ms | 20 ms | 40 Mel | 125–7500 Hz | 13 |
| BFCC | 10 ms | 10 ms | 22 Bark | 80–7600 Hz | 22 |

Select **Yes**, **No**, **Noise** or **Silence** to load a one-second WAV
from the bundled test data. **+ Compare** adds a second file, initially
Noise (Yes if A is already the Noise preset). Both sources share the algorithm,
time axis and chart scales. Each keeps its source sample rate, so use matching
rates for direct comparisons. Time coordinates use frame hops. Shorter
recordings leave a blank tail.

- **Heatmap** defaults to Row, with a shared range per coefficient across
  both files. Global uses a single range over all coefficients. Fixed clips
  the display to the entered minimum and maximum.
- **Coefficient curve** uses raw values and a shared vertical scale.
- **Spectrogram** uses a Hann window with the selected window and hop,
  zero padding to a power of two and a Q15 real FFT. The one-sided amplitude
  scale runs from −100 to 0 dBFS. Long files use at most 1,600 sampled
  time columns, so brief events may be omitted from this preview.
- **Statistics** reports the mean, population variance, standard deviation
  and extrema over every frame of each coefficient.

Display settings do not affect the exported values or statistics.
Click the heatmap or enter a zero-based frame index to inspect raw coefficients.
Float32 BIN exports the unscaled matrix in little-endian frame-major order
without a header, matching the native demos. The matrix limit is 64 MiB.
Extraction time includes processor setup, processing and coefficient copies.

## Language and CI

Use **中文** or **English** in the header to switch all pages without
reloading audio or recomputing features. English is the default. The browser
remembers the selection when local storage is available. File names and
native console output stay in their original form.

The GitHub Actions Build workflow runs `build_web` on pushes and pull requests.
Download and unpack **CherryAVP-Web** to get the standalone CherryAVP.html
and all assets for static hosting.
