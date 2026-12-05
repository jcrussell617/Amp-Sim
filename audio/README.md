# Recorded Guitar Audio Evidence

These recordings demonstrate the Amp Sim Capstone processor on one real guitar performance. The offline renderer processes the same dry input at four gain settings, keeping the performance identical for comparison. This is a real recording, rather than the renderer's synthetic input.

## Recording setup

| Item | Setting or equipment |
|---|---|
| Guitar | Aristides 080s |
| Audio interface | Universal Audio Volt 276 |
| Recording software | Studio One 6 |
| Source | Dry guitar recording supplied by Jacob Russell |
| WAV sample rate | 44,100 Hz |
| Rendered WAV bit depth | 24-bit integer PCM |
| WAV channel count | 2 (stereo export) |
| Duration | 48.000 seconds |
| Frames per channel | 2,116,800 |
| Dry peak | -12.887 dBFS |
| Dry RMS | -36.014 dBFS |

The exported dry reference in `offline-results/` and all four processed WAVs have the format and duration above. The original `audio/dry.wav` may use a different PCM encoding; its bit depth has not been separately established in this evidence review. The two-channel export does not imply two separate guitar performances or stereo effects.

Pickup selection, tuning, guitar volume/tone positions, interface input gain, instrument-mode setting, Volt Vintage/76 compressor states, Studio One recording buffer, and track/master processing settings were not documented. No particular values are claimed for those settings. These details would be needed to reproduce the original capture exactly. The supplied WAV is sufficient to repeat the software processing.

## Folder layout

Save this README as `audio/README.md`. The expected layout from the repository root is:

```text
audio/
  README.md
  dry.wav                  # Original input recording
  offline-results/
    dry.wav                # Renderer-exported dry reference
    gain_0dB.wav
    gain_12dB.wav
    gain_24dB.wav
    gain_36dB.wav
    levels.csv
```

The renderer creates the contents of `offline-results/`. Filenames in that directory should match `levels.csv`. Remove download suffixes such as `(1)` if they appear in local copies. The dry reference bypasses the processor completely. The 0 dB gain render still passes through the complete DSP chain and is not a bypass recording.

## Offline processing settings

| Parameter | Value |
|---|---|
| Gain sweep | 0, 12, 24, and 36 dB |
| Bass | 0 dB |
| Mid | 0 dB |
| Treble | 0 dB |
| Presence | 0 dB |
| Output volume | -12 dB on processed files |
| Base sample rate | Input rate, 44.1 kHz |
| Internal oversampled rate | 176.4 kHz |
| Offline processing block size | 512 frames, with a shorter final block if needed |
| Output encoding | 24-bit PCM WAV, preserving input rate and channel count |
| Normalization / volume matching | None |
| Processor state | A fresh processor for each render |

These values come from the renderer source. The offline block size is a software rendering setting, independent of the interface buffer used while recording. GUI knob positions and audio-device settings do not control the offline renderer.

Neutral EQ means the four adjustable tone controls are at 0 dB. Fixed voicing filters remain active:

1. Input high-pass at 70 Hz and a -8 dB low shelf centered at 250 Hz.
2. One shared 4x oversampling section containing three `tanh` clipping stages. Between stages 1 and 2, filters apply a 150 Hz high-pass and an 8 kHz low-pass. A 7 kHz low-pass sits between stages 2 and 3.
3. Return to the original sample rate, then Bass, Mid, Treble, and Presence filters.
4. Two cascaded 5.2 kHz low-pass filters, followed by output volume.

The gain control increases the drive into the fixed clipping curves. It also increases the drive of the second and third stages. The displayed dB setting is not the total gain of the full chain. This version uses speaker-style filtering rather than a cabinet impulse response. It includes no noise gate, reverb, or other pedal effects.

## Measured output levels

Values below are rounded from the supplied `levels.csv`. RMS is calculated over all samples and both channels, including pauses.

| File | Gain | Peak (dBFS) | RMS (dBFS) | Samples at or above full scale |
|---|---:|---:|---:|---:|
| `dry.wav` | Bypass | -12.887 | -36.014 | 0 |
| `gain_0dB.wav` | 0 dB | -26.626 | -49.592 | 0 |
| `gain_12dB.wav` | 12 dB | -12.555 | -27.216 | 0 |
| `gain_24dB.wav` | 24 dB | -11.156 | -16.889 | 0 |
| `gain_36dB.wav` | 36 dB | -10.857 | -13.976 | 0 |

The CSV's `input` row describes the source before rendering. Its `dry.wav` row describes the exported reference. CSV measurements use the floating-point signal before PCM encoding, so a remeasurement of the WAV can differ slightly through quantization.

Zero full-scale samples means these renders did not reach the renderer's digital full-scale threshold. It does not establish that every part of the original recording path was free of distortion. Intentional soft clipping remains part of the amp simulation.

## Reproduce on Windows

Run from the repository root in PowerShell. Place the source recording at `audio/dry.wav` first. Use a configured C++ build environment.

```powershell
cmake --preset debug
cmake --build --preset debug --target AmpSimOffline

& ".\build\debug\AmpSimOffline.exe" --input ".\audio\dry.wav" ".\audio\offline-results-recheck"
```

The output directory must be new or empty. A separate `offline-results-recheck` directory preserves the evidence already committed.

For macOS, from the configured project root:

```bash
cmake --build --preset debug --target AmpSimOffline
./build/debug/AmpSimOffline --input ./audio/dry.wav ./audio/offline-results-recheck
```

## Source version and test evidence

Settings were checked against repository revision [`c22d722df7757b374fcaac110d3795ed1e3e833c`](https://github.com/jcrussell617/Amp-Sim/commit/c22d722df7757b374fcaac110d3795ed1e3e833c). The exact local source revision and working-tree state used to build the supplied renderer were not captured with the audio. This reference revision is not a verified build identifier for these recordings.

To record the current checkout before committing, run:

```powershell
git rev-parse HEAD
git status --short
```

Record the resulting source revision with future renders, including any local DSP changes. The later commit that adds audio evidence may have a different hash from the code used to render it.

The Windows processor test output supplied with this project ended with `All AmpProcessor tests passed`. To build and save a new test run:

```powershell
New-Item -ItemType Directory -Force .\evidence | Out-Null
cmake --build --preset debug --target AmpSimTests
& ".\build\debug\AmpSimTests.exe" 2>&1 |
    Tee-Object -FilePath ".\evidence\distortion-tests.txt"
$LASTEXITCODE
```

An exit code of 0 indicates successful completion. Preserve any failures in the output and investigate them before describing the run as passing.

## Listening and interpretation

The processed files have substantially different levels. Compare them at similar listening volume when judging tone. Keep these original renders unchanged. If preparing volume-matched demonstration files, store separate copies and describe how they were matched.

These files support comparisons of distortion character, sustain, noise, and note clarity on the same performance. `levels.csv` contains peak and RMS measurements, not THD or latency measurements. THD evidence comes from the separate sine-wave processor tests. Offline rendering does not measure live responsiveness, CPU stability, or physical input-to-output latency.

## Source references

- [Offline renderer](https://github.com/jcrussell617/Amp-Sim/blob/c22d722df7757b374fcaac110d3795ed1e3e833c/tools/OfflineRender.cpp)
- [Amp processor](https://github.com/jcrussell617/Amp-Sim/blob/c22d722df7757b374fcaac110d3795ed1e3e833c/src/dsp/AmpProcessor.cpp)
- [Fixed voicing settings](https://github.com/jcrussell617/Amp-Sim/blob/c22d722df7757b374fcaac110d3795ed1e3e833c/src/dsp/AmpProcessor.h)
- [Oversampling implementation](https://github.com/jcrussell617/Amp-Sim/blob/c22d722df7757b374fcaac110d3795ed1e3e833c/src/dsp/Oversampling4x.h)
