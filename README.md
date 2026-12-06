# Amp Sim Capstone

A standalone guitar amplifier simulator by Jacob Russell, built in C++17 with JUCE 9.0.1 and CMake. It processes live guitar input with three-stage soft-clipping distortion, tone controls, and 4x oversampling.

![Amp Sim interface](docs/assets/application.png)

## Features

- Gain, Bass, Mid, Treble, Presence, and Output controls.
- Input 1 / Input 2 selection, dry bypass, and peak meters.
- Audio-device, sample-rate, and buffer-size configuration.
- Driver-reported latency display and CSV logging, with separate oversampling FIR delay.
- Automated DSP tests and an offline WAV renderer sharing the live processor.
- Recorded guitar comparisons at four gain settings.

The selected live input feeds both output channels. The offline renderer preserves mono/stereo file channels. This is a waveshaping prototype, not a circuit model of a named amplifier. Cabinet IRs, a noise gate, presets, and plug-in formats are future work.

## Build and run

Install Git, **CMake 3.25 or newer**, Ninja, and a C++17 toolchain. The preset file uses schema version 6. Windows users need Visual Studio 2022's Desktop development with C++ tools and a Developer PowerShell environment. On macOS, install Xcode command-line tools. The first configure downloads JUCE.

From the project root:

```sh
cmake --preset debug
cmake --build --preset debug
ctest --test-dir build/debug --output-on-failure --verbose
```

Windows PowerShell:

```powershell
& ".\build\debug\AmpSim_artefacts\Debug\Amp Sim Capstone.exe"
```

macOS:

```bash
open "build/debug/AmpSim_artefacts/Debug/Amp Sim Capstone.app"
```

Connect the guitar to an interface instrument input, select the device in **Audio Settings**, and select the matching input channel. Begin with neutral tone controls and Output at -12 dB or lower. Disable interface direct monitoring to hear the processed path alone. See the [user guide](docs/USER_GUIDE.md) for routing and troubleshooting.

## Recorded evidence

The real-guitar take uses an **Aristides 080s**, **Universal Audio Volt 276**, and **Studio One 6**. All processed comparisons use the same performance, neutral EQ, and -12 dB Output. The renders are not volume matched.

- [Audio setup and measurements](audio/README.md)
- [Dry reference](audio/offline-results/dry.wav)
- [12 dB gain](audio/offline-results/gain_12dB.wav)
- [24 dB gain](audio/offline-results/gain_24dB.wav)
- [36 dB gain](audio/offline-results/gain_36dB.wav)
- [Peak/RMS measurements](audio/offline-results/levels.csv)

From PowerShell, render into a new or empty directory:

```powershell
cmake --build --preset debug --target AmpSimOffline
& ".\build\debug\AmpSimOffline.exe" --input ".\audio\dry.wav" ".\audio\offline-results-recheck"
```

## Documentation

| Reader or task | Document |
|---|---|
| Install and build | [Build guide](docs/BUILD.md) |
| Play guitar and use controls | [User guide](docs/USER_GUIDE.md) |
| Understand or extend the implementation | [Architecture](docs/ARCHITECTURE.md) |
| Repeat tests and interpret evidence | [Test plan and results](docs/TEST_PLAN.md) |
| Review evidence provenance | [Evidence index](evidence/README.md) |
| Assemble and submit the final project | [Final deliverable checklist](docs/FINAL_DELIVERABLE.md) |
| Preview the showcase webpage | [Webpage source](docs/index.html) |
| Review development history | [Original milestone scaffold](docs/MILESTONES.md) |
| Consult research notes | [Sources](docs/SOURCES.md) |

## Validation and limits

Windows processor-test output supplied by the developer reports all tests passed, including distortion progression at 44.1 and 48 kHz. Guitar testing found clearer high-gain tone. The committed WAVs provide repeatable listening evidence. These observations do not establish a measured physical round trip or a completed long-duration CPU/dropout matrix.

The earlier driver report was 9.91 ms combined input/output at 44.1 kHz and 128 samples. The oversampling FIR pair contributes another 32 base-rate samples (0.726 ms at 44.1 kHz). This is not a measured end-to-end latency result. See the test plan for provenance and remaining checks.

Current documentation reflects source revision `cc7c29da55db442cc65f943542a23da670c82814`. DSP code last changed in `c22d722df7757b374fcaac110d3795ed1e3e833c`. New documentation commits will have different hashes.

## Project status and third-party software

This is an academic prototype. Windows and macOS have been used during development, but the final Release build on each platform needs its own recorded verification. Linux is not a tested deliverable. There is no installer or in-app recording feature.

A project license has not yet been selected. JUCE retains its own licensing terms. Dependency/license notes belong with any distributed executable. The original `README-High-Gain.md` and `compatibility-test-results.txt` are historical implementation evidence; their installation and pending-validation wording predates later developer testing.
