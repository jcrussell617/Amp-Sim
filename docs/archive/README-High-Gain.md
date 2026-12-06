# High-Gain Distortion Prototype

## What changes

The old signal chain used one `tanh` stage. This version uses three stages, with progressively more drive as Gain increases:

1. Input high-pass at **70 Hz**.
2. Low-shelf bass cut: **−8 dB centered at 250 Hz**.
3. **4× FIR oversampling**, containing:
   - Stage 1: `tanh` with the existing input gain.
   - Interstage high-pass at **150 Hz** and low-pass at **8 kHz**.
   - Stage 2: `tanh`, with drive increasing from **1× to 6×** across the Gain range.
   - Interstage low-pass at **7 kHz**.
   - Stage 3: `tanh`, with drive increasing from **1× to 2.5×** across the Gain range.
4. Filtered return to the original sample rate.
5. Existing Bass, Mid, Treble, and Presence controls.
6. Two **5.2 kHz** low-pass filters, giving a **24 dB/octave** ultimate roll-off.
7. Output volume.

This is intended to produce tighter bass, earlier saturation, and less high-frequency fizz. **Tone improvement has not been verified with your guitar.** It uses simple speaker-style filtering rather than a cabinet impulse-response model. Oversampling reduces aliasing but does not eliminate every distortion artifact.

Gain and Output remain separate, and the Gain knob still reads **0–36 dB**. Extra internal stage drive now depends on that knob; the number is no longer the total gain of the entire preamp. No extra UI control is needed.

## Install

Keep a Git commit of your current version before replacing files. Copy these five files into the matching locations in your repository:

| File | Action |
|---|---|
| `src/dsp/AmpProcessor.h` | Replace |
| `src/dsp/AmpProcessor.cpp` | Replace |
| `src/dsp/Oversampling4x.h` | **Add this new header** |
| `src/MainComponent.cpp` | Replace |
| `tests/AmpProcessorTests.cpp` | Replace |

No CMake or offline-renderer changes are required.

The `previous-version` folder contains the original four modified files from GitHub commit `dbfd9f7f958b63400d3e628db667a3fc7ac5b4d2`. It is included for comparison and rollback, **not installation**. If you have other local edits to these files, merge them rather than overwrite.

Nothing has been committed or pushed to GitHub.

## Build and test

Run from your repository root:

```sh
cmake --build --preset debug
ctest --test-dir build/debug --output-on-failure --verbose
```

### Windows launch

```powershell
& ".\build\debug\AmpSim_artefacts\Debug\Amp Sim Capstone.exe"
```

### macOS launch

```sh
open "build/debug/AmpSim_artefacts/Debug/Amp Sim Capstone.app"
```

## Try with guitar

Disable interface direct monitoring. Use neutral tone controls and low Output.

Start Gain at **18 or 24 dB** and compare with the prior version at similar listening volume. Try palm-muted low notes, chords, and sustained single notes.

More saturation can also amplify noise. There is no noise gate in this version. Check CPU usage and stability at your usual buffer setting because oversampling adds work.

The full bypass still passes the dry signal, without the processing delay.

## Latency

The oversampling FIR pair adds **32 base-rate samples**:

| Sample rate | Additional FIR latency |
|---|---:|
| 44.1 kHz | 0.726 ms |
| 48 kHz | 0.667 ms |

The footer displays this separately from driver-reported latency. The extra CSV columns are:

- `dsp_fir_latency_samples`
- `dsp_fir_latency_ms`

Logs now use **`latency-high-gain.csv`** in the same `AmpSimCapstone` settings folder. The old `latency.csv` is kept unchanged.

Driver-reported combined latency is still driver-only; no loopback result is claimed. The 32-sample value accounts for the FIR pair, not the entire frequency-dependent phase/group delay of all tone and interstage filters.

## Numerical results

Test conditions: **200 Hz sine, −20 dBFS peak input, 48 kHz sample rate, neutral tone controls**. Measured harmonic distortion uses harmonics 2–9 relative to the fundamental.

| Gain | Previous voiced single stage | New chain |
|---|---:|---:|
| 0 dB | 0.048% | 0.009% |
| 12 dB | 0.743% | 4.719% |
| 24 dB | 8.942% | 31.586% |
| 36 dB | 32.702% | 37.770% |

These are engineering comparisons, not a tone-quality score. Low Gain can still be quite clean on a decaying or quiet guitar signal.

## Validation

The actual new DSP and test source compiled and passed using a temporary minimal JUCE compatibility harness. Tests cover:

- Distortion progression and voicing.
- Stereo isolation and state reset.
- Silence, finite output, and output scaling.
- Oversampler unity response and its 32-sample delay.
- A selected 13 kHz alias component.
- Output consistency across callback block sizes.

The selected alias test is one signal, not a complete aliasing characterization.

The actual offline-renderer source also ran with the new DSP through a compatibility adapter using libsndfile. The synthetic gain sweep exported finite WAVs with zero pre-export samples at or above full scale.

**The temporary adapters are not included and are not JUCE.** A full JUCE/CMake build, GUI check, and live CPU, latency, and guitar test are still required on your machine. MainComponent's new display and logging code was inspected but was not built in the authoring environment.

## Examples

The `examples` folder contains old and new synthetic renders at **12 and 24 dB Gain**. They are **RMS-matched to −24 dBFS** for comparison; this is not perceived-loudness matching. The core renderer does not apply this matching.

They use the same generated input as the earlier offline test. The `before` files are your earlier renders; the `after` files were generated with the new processor through the temporary compatibility adapter.

Synthetic examples are useful for hearing progression but cannot establish whether palm-muted real guitar sounds convincing.
