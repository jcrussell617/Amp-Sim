# Architecture and developer guide

This describes source revision `cc7c29da55db442cc65f943542a23da670c82814`, including the high-gain DSP introduced in `c22d722df7757b374fcaac110d3795ed1e3e833c`.

## Components

| File | Responsibility |
|---|---|
| `src/Main.cpp` | JUCE application entry point and window |
| `src/MainComponent.*` | Controls, audio-device setup, selected-input routing, bypass, meters, and latency logging |
| `src/dsp/AmpProcessor.*` | Parameters, smoothing, biquad filters, distortion, and per-channel state |
| `src/dsp/Oversampling4x.h` | Fixed-size 4x interpolation/decimation FIR implementation |
| `tests/AmpProcessorTests.cpp` | Standalone processor and oversampler checks |
| `tools/OfflineRender.cpp` | WAV input/output, gain sweep, and peak/RMS reporting using the same `AmpProcessor` |

`previous-version/` contains historical code. It is not part of the current targets. CMake lists source files explicitly. There is no plug-in target.

## Live routing and ownership

`MainComponent::prepareToPlay()` prepares the processor for the device sample rate and two channels. The callback reads Input 1/2 selection, copies that channel to output 0, and duplicates it to output 1. An `AudioBuffer` view limits processing to the callback's active region. Bypass skips the processor entirely.

The GUI writes parameters into atomics. The callback loads them, updates the filters, and processes samples. Gain, Output, and extra stage drives use 20 ms multiplicative smoothing. EQ coefficients update per block and are not independently smoothed, so rapid tone changes still need listening checks. Filter and oversampling state is independent per channel.

The audio thread updates atomic input/output peaks. A 30 Hz message-thread timer reads peaks and draws decaying meters. Roughly twice per second, it also checks the device configuration. CSV writing occurs on the message thread, not in the callback.

## DSP order

| Order | Operation | Rate |
|---|---|---|
| 1 | 70 Hz high-pass, Q 0.707 | Base |
| 2 | -8 dB low shelf at 250 Hz, Q 0.707 | Base |
| 3 | FIR interpolation | Base to 4x |
| 4 | Stage 1: `tanh(x * drive1)` | 4x |
| 5 | 150 Hz high-pass and 8 kHz low-pass, Q 0.707 | 4x |
| 6 | Stage 2: `tanh(x * drive2)` | 4x |
| 7 | 7 kHz low-pass, Q 0.707 | 4x |
| 8 | Stage 3: `tanh(x * drive3)` | 4x |
| 9 | FIR decimation | 4x to base |
| 10 | Bass shelf 120 Hz (Q 0.707), Mid bell 750 Hz (Q 0.8), Treble shelf 3.2 kHz (Q 0.707), Presence bell 4.5 kHz (Q 1.0) | Base |
| 11 | Two 5.2 kHz low-pass sections, Q 0.707 each | Base |
| 12 | Output multiplier | Base |

For gain `G` in the GUI's 0-36 dB range, the steady-state drive targets are:

```text
drive1 = 10^(G / 20)
drive2 = 1 + 5 * (G / 36)
drive3 = 1 + 1.5 * (G / 36)
```

The fixed `tanh` curves saturate smoothly. Filtering before/between stages changes what drives the next nonlinearity. Post-distortion EQ changes the resulting balance. The final low-passes provide speaker-style roll-off, not a measured cabinet response. Their nominal cutoff is limited to 0.45 times the base rate if needed at low sample rates.

## Oversampling and delay

Each channel owns one `Oversampling4x`. Its matched 129-tap symmetric FIR filters use a Blackman-windowed sinc, DC-normalized coefficients, and a cutoff of 0.1 cycles per high-rate sample. Interpolation uses polyphase convolution. Decimation calculates the selected output phase. Fixed arrays hold history and coefficients.

All three nonlinear stages share the same 4x region. A 48 kHz device therefore processes them at 192 kHz, not successively at 192, 768, and 3072 kHz. The FIR pair's 32-base-sample delay equals `(129 - 1) / 4`. This excludes the frequency-dependent delay of the IIR filters. Bypass does not compensate this delay.

`getLatencySamples()` exposes the FIR delay for display and tests. It is not a measured total round trip. A focused test checks one 13 kHz alias component; it does not establish broadband alias elimination.

## Offline renderer

`renderOfflineWavs()` creates a fresh processor for each pass, sets parameters before `prepare()`, and processes 512-frame chunks including partial final chunks. It accepts mono/stereo WAVs from 8 to 192 kHz and retains their rate and channel count. Dry skips processing. Processed passes use 0/12/24/36 dB Gain, 0 dB tone controls, and -12 dB Output.

Levels are measured before 24-bit PCM encoding across all channels and frames. No loudness normalization occurs. Output lengths match the input: no extra filter tail is appended and the processing delay is not trimmed. Compare aligned copies if doing sample-accurate A/B work. Decoder/float arithmetic differences can prevent byte-identical exports across platforms.

## Extending the project

Keep audio processing free of file access, logging, GUI calls, blocking locks, and dynamic allocation. Prepare fixed state before processing. Current code recomputes EQ coefficients per block and uses atomic operations; sustained CPU and scheduling behavior still require profiling. Do not equate these design choices with verified hard real-time guarantees.

For DSP changes, rebuild and run `AmpSimTests`, repeat the recorded input sweep in a new directory, inspect levels, and listen at comparable playback volume. Preserve existing evidence. New controls require updates to parameter storage, GUI initialization/ranges, processor behavior, and documentation. Keep recorded evidence tied to the source used for the render.
