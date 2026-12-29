# WAV 转换为 CherryAVP 音频格式

本文以 `input.wav` 为输入，使用 FFmpeg 生成 CherryAVP 示例中常用的音频格式。

先确认输入 WAV 的参数：

```bash
ffprobe -hide_banner -v error \
  -show_entries stream=codec_name,sample_rate,channels,bits_per_sample \
  -of default=noprint_wrappers=1 input.wav
```

## AFE 3A PCM 测试

生成带噪音和回声的测试 PCM：

```bash
ffmpeg -hide_banner -y \
  -stream_loop -1 -i examples/files/jinitaimei.wav \
  -f lavfi -i "sine=frequency=440:duration=5" \
  -f lavfi -i "anoisesrc=color=pink:duration=5:amplitude=0.08" \
  -filter_complex "[0:a]aresample=16000,pan=mono|c0=0.5*c0+0.5*c1,atrim=duration=5,asetpts=PTS-STARTPTS[voice];[1:a]asplit=2[far][farecho];[farecho]aecho=0.9:0.95:40|80|120:0.5|0.35|0.2[echoed];[voice][echoed][2:a]amix=inputs=3:duration=first[near]" \
  -map "[far]" -ar 16000 -ac 1 -f s16le far.pcm \
  -map "[near]" -ar 16000 -ac 1 -f s16le near.pcm
```

运行 AFE 3A demo，输出处理后的 PCM：

```bash
./afe_3a_demo near.pcm far.pcm output.pcm 16000 0 1 1 1 1
```

`near.pcm` 是麦克风输入（jinitaimei 人声 + 440Hz 回声 + 粉红噪声），
`far.pcm` 是扬声器参考信号，输出为 16-bit 单声道 PCM。

### AEC + NS 双讲相关性测试

在 CherryAVP 根目录运行以下命令，需要 Python 3 和 NumPy。浮点 AEC 示例在 x86 上默认使用通用 C 实现，便于检查嵌入式平台使用的处理路径。如需恢复 SSE2 自动检测，可在配置时指定 `-DAFE_3A_DEMO_FORCE_C=OFF`。两个示例均使用定点降噪 NSX。

```bash
cmake -S examples -B build-aec -DCMAKE_BUILD_TYPE=Release
cmake --build build-aec --target afe_3a_demo
cmake -S examples -B build-aecm -DCMAKE_BUILD_TYPE=Release -DCONFIG_CHERRYAVP_AFE_3A_AEC_FIXED=ON
cmake --build build-aecm --target afe_3a_demo
python3 examples/afe_3a_correlation.py build-aec/examples/afe_3a_demo build-aecm/examples/afe_3a_demo
```

帧数设为 0 时处理整个文件。后面四个开关依次控制 AEC、NS、AGC、VAD，1 开启，0 关闭，省略的开关默认开启。
脚本传入 `16000 0 1 1 0 0`，仅开启 AEC 和 NS。
比较同一算法优化前后的两个示例程序时，可加 `--check-identical` 检查两组完整输出 PCM 是否逐样本一致。

脚本使用 `examples/files/testdata` 中的 yes 和 no 录音轮流充当近端与远端，叠加 20、29、43 ms 三路模拟回声及背景噪声。
先用独立的近端语音估计处理延迟，再对齐输出。跳过 3 秒远端单讲后，在 8 秒双讲中选取近端和模拟回声的帧功率均高于各自峰值功率 −30 dB 的 10 ms 帧，拼接后计算 Pearson 相关系数。

- `near` 越接近 1，输出与干净近端语音的波形越相似。
- `echo` 的绝对值越小，输出与已知模拟回声的线性相关性越弱。该指标不能直接表示回声衰减量。

### 与 SpeexDSP 对比

`afe_speex_compare.c` 仅用于主机对比测试，需要包含 MDF、预处理和 KISS FFT 的完整 SpeexDSP 源码。
以下 Bash 命令使用 Bouffalo SDK 的 `components/multimedia/speexdsp` 目录，先将 `BOUFFALO_SDK` 指向 SDK 根目录。

```bash
src="$BOUFFALO_SDK/components/multimedia/speexdsp"
for type in fixed float; do
    flags=(-DFLOATING_POINT)
    if [ "$type" = fixed ]; then
        flags=(-DFIXED_POINT -DDISABLE_FLOAT_API -DDB_DOWN_441_PATCH)
    fi
    for ms in 128 50; do
        gcc -O3 -DNDEBUG -fno-builtin -fomit-frame-pointer -DUSE_KISS_FFT "${flags[@]}" \
            -DSPEEX_TAIL_MS="$ms" -I"$src/include" -I"$src/include/speex" \
            examples/afe_speex_compare.c "$src"/src/{mdf,preprocess,fftwrap,filterbank,kiss_fft,kiss_fftr}.c \
            -lm -o "build-aec/speex-$type-$ms"
    done
done
python3 examples/afe_3a_correlation.py --repeat 12 build-aec/examples/afe_3a_demo \
    build-aecm/examples/afe_3a_demo build-aec/speex-{fixed,float}-{128,50}
```

SpeexDSP 使用 160 点一帧，预处理器关联回声消除器，保留默认降噪参数，关闭 AGC 和 VAD。
128 ms 沿用 SDK `testecho.c` 的滤波时长，按 10 ms 帧向上取整为 130 ms。50 ms 用于接近 CherryAVP 浮点 AEC 默认的 48 ms 滤波时长。
`--repeat 12` 在相关性测试后，轮换程序顺序，每组录音各运行 12 次，汇总 24 次处理 12 秒音频的 CPU 时间中位数和四分位区间。计时排除初始化和文件读写。

## PCM WAV

16-bit little-endian PCM：

```bash
ffmpeg -i input.wav -c:a pcm_s16le output_pcm_s16le.wav
```

其他常用 PCM 位宽：

```bash
ffmpeg -i input.wav -c:a pcm_s8     output_pcm_s8.wav
ffmpeg -i input.wav -c:a pcm_s24le  output_pcm_s24le.wav
ffmpeg -i input.wav -c:a pcm_s32le  output_pcm_s32le.wav
```

## IMA ADPCM

CherryAVP 的 WAV ADPCM 解码器对应 IMA ADPCM WAV：

```bash
ffmpeg -i input.wav -c:a adpcm_ima_wav output_adpcm_ima.wav
```

ADPCM 会按 WAV block 对齐，最终时长可能比原始 PCM 多几个采样点。

## G.711 A-law / u-law

G.711 A-law：

```bash
ffmpeg -i input.wav -c:a pcm_alaw output_g711a.wav
```

G.711 u-law：

```bash
ffmpeg -i input.wav -c:a pcm_mulaw output_g711u.wav
```

如果目标是电话语音，通常使用单声道 8 kHz：

```bash
ffmpeg -i input.wav -ar 8000 -ac 1 -c:a pcm_alaw output_g711a_8k_mono.wav
ffmpeg -i input.wav -ar 8000 -ac 1 -c:a pcm_mulaw output_g711u_8k_mono.wav
```

## G.722

G.722 通常使用单声道 16 kHz、64 kbps：

```bash
ffmpeg -i input.wav -ar 16000 -ac 1 -c:a adpcm_g722 output_g722.wav
```

## AAC

生成 ADTS AAC：

```bash
ffmpeg -i input.wav -c:a aac -b:a 128k -f adts output.aac
```

生成 M4A/MP4 中的 AAC：

```bash
ffmpeg -i input.wav -c:a aac -b:a 128k output.m4a
```

## ALAC

ALAC 通常放在 M4A 容器中：

```bash
ffmpeg -i input.wav -c:a alac output_alac.m4a
```

## FLAC

```bash
ffmpeg -i input.wav -c:a flac output.flac
```

指定压缩级别，`0` 最快，`12` 压缩率最高：

```bash
ffmpeg -i input.wav -c:a flac -compression_level 5 output.flac
```

## MP3

使用 FFmpeg 内置 MP3 编码器：

```bash
ffmpeg -i input.wav -c:a mp3 -b:a 128k output.mp3
```

使用 libmp3lame：

```bash
ffmpeg -i input.wav -c:a libmp3lame -q:a 4 output.mp3
```

## Opus

生成 Ogg Opus：

```bash
ffmpeg -i input.wav -ar 48000 -c:a libopus -b:a 128k output.opus
```

或者显式指定 Ogg 容器：

```bash
ffmpeg -i input.wav -ar 48000 -c:a libopus -b:a 128k -f ogg output_opus.ogg
```

## Vorbis

生成 Ogg Vorbis：

```bash
ffmpeg -i input.wav -c:a libvorbis -q:a 5 -f ogg output_vorbis.ogg
```

## SBC

SBC 是裸码流，没有 WAV 头，使用 `.sbc` 文件保存：

```bash
ffmpeg -i input.wav \
  -ar 44100 -ac 2 \
  -c:a sbc -b:a 128k -f sbc output.sbc
```

SBC 允许的采样率通常为 `16000`、`32000`、`44100` 或 `48000` Hz，声道一般为单声道或双声道。

## AMR-NB

AMR-NB 必须使用单声道 8 kHz。FFmpeg 需要编译时启用 AMR-NB encoder，例如 `libopencore_amrnb`：

```bash
ffmpeg -i input.wav \
  -ar 8000 -ac 1 \
  -c:a libopencore_amrnb -b:a 12.2k \
  -f amr output.amr
```

当前系统的 FFmpeg 如果提示：

```text
Unknown encoder 'libopencore_amrnb'
```

说明该 FFmpeg 没有编译 AMR-NB 编码器，需要安装或重新编译带 AMR encoder 的 FFmpeg。

## AMR-WB

AMR-WB 必须使用单声道 16 kHz。FFmpeg 需要启用 `libvo_amrwbenc`：

```bash
ffmpeg -i input.wav \
  -ar 16000 -ac 1 \
  -c:a libvo_amrwbenc -b:a 23.85k \
  -f amr output.awb
```

常用 AMR-WB 码率包括 `6.60k`、`8.85k`、`12.65k`、`14.25k`、`15.85k`、`18.25k`、`19.85k`、`23.05k` 和 `23.85k`。

## 一次生成常用格式

以下命令以 `jinitaimei.wav` 为例：

```bash
INPUT=custom_demo/sd_fatfs/CherryAVP/examples/files/jinitaimei.wav
OUT=custom_demo/sd_fatfs/CherryAVP/examples/files

ffmpeg -i "$INPUT" -c:a adpcm_ima_wav "$OUT/jinitaimei_adpcm_ima.wav"
ffmpeg -i "$INPUT" -c:a pcm_alaw       "$OUT/jinitaimei_g711a.wav"
ffmpeg -i "$INPUT" -c:a pcm_mulaw      "$OUT/jinitaimei_g711u.wav"
ffmpeg -i "$INPUT" -ar 16000 -ac 1 -c:a adpcm_g722 "$OUT/jinitaimei_g722.wav"
ffmpeg -i "$INPUT" -c:a aac -b:a 128k   "$OUT/jinitaimei_aac.m4a"
ffmpeg -i "$INPUT" -c:a alac            "$OUT/jinitaimei_alac.m4a"
ffmpeg -i "$INPUT" -c:a flac            "$OUT/jinitaimei.flac"
ffmpeg -i "$INPUT" -c:a libmp3lame -q:a 4 "$OUT/jinitaimei.mp3"
ffmpeg -i "$INPUT" -ar 48000 -c:a libopus -b:a 128k "$OUT/jinitaimei.opus"
ffmpeg -i "$INPUT" -c:a libvorbis -q:a 5 -f ogg "$OUT/jinitaimei_vorbis.ogg"
ffmpeg -i "$INPUT" -ar 44100 -ac 2 -c:a sbc -b:a 128k -f sbc "$OUT/jinitaimei.sbc"
```

AMR 命令需要单独设置采样率和声道，不能直接沿用上面的双声道 44.1 kHz 输入参数。

## 检查输出格式

```bash
ffprobe -hide_banner -v error \
  -show_entries format=format_name \
  -show_entries stream=codec_name,sample_rate,channels,bits_per_sample \
  -of default=noprint_wrappers=1 output_file
```

## MFCC 可视化

`mfcc_demo` 输出的是 raw `float32` bin，可以直接画热力图：

```bash
python3 custom_demo/sd_fatfs/CherryAVP/examples/plot_mfcc.py \
  custom_demo/sd_fatfs/CherryAVP/examples/files/mfcc_output.bin
```

默认会保存成同名 `.png`。如果要交互式弹窗：

```bash
python3 custom_demo/sd_fatfs/CherryAVP/examples/plot_mfcc.py \
  input.bin --show
```

查看本机是否具备某个编码器：

```bash
ffmpeg -hide_banner -encoders | grep -Ei \
  'aac|alac|amr|adpcm|flac|mp3|opus|vorbis|sbc|pcm'
```

## 音频流式编解码

在 CherryAVP 根目录构建示例，使用 16 kHz 单声道 PCM 测试 FLAC 无损回读。

```bash
cmake -S examples -B build
cmake --build build --target audio_codec_encode_stream_demo audio_codec_decode_stream_demo
ffmpeg -y -i input.wav -ar 16000 -ac 1 -f s16le input.pcm
build/examples/audio_codec_encode_stream_demo flac input.pcm output.flac 16000 1
build/examples/audio_codec_decode_stream_demo flac output.flac decoded.pcm
cmp input.pcm decoded.pcm
```

编码命令为 `audio_codec_encode_stream_demo <codec> <input.pcm> <output> <rate> <channels> [frame_count]`。
输入为无文件头的交错 PCM16，采样率和声道数须与输入一致。省略帧数或传入 0 时处理整个文件。

| 编码参数 | 输出文件 | 解码参数 | 输入限制 |
| --- | --- | --- | --- |
| g711a、g711u | WAV | wav | 单声道或双声道 |
| g722 | WAV | wav | 16000 Hz 单声道，输出 64 kbps |
| adpcm | WAV IMA ADPCM | wav | 单声道或双声道，每块每声道 505 个采样点 |
| amr | AMR-NB | amr | 8000 Hz 单声道，输出 12.2 kbps，每帧 160 个采样点 |
| flac | FLAC | flac | 单声道或双声道，压缩等级 5 |
| opus | Ogg Opus | ogg | 8000、12000、16000、24000 或 48000 Hz，单声道或双声道，每帧 20 ms |
| vorbis | Ogg Vorbis | ogg | 8000～65535 Hz，单声道或双声道，质量参数为 0.4 |

示例接受 1～65535 Hz 范围内各编码器支持的采样率。G.722、IMA ADPCM 和 AMR-NB 在末尾补零至完整采样对、编码块或帧。
Ogg Opus 写入预跳过量和结束位置。当前解码示例按完整帧输出 PCM，会保留 Opus 编码延迟和末尾填充。

ALAC 裸包回环见 `audio_codec_loopback_demo.c`。打开编码器时将 `alac_config.decoder_config` 指向 `alac_dec_config_t`，即可取得解码所需的 magic cookie。
