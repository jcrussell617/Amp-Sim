# Evidence index

This index separates committed artifacts from previously reported observations and checks that remain open. Reviewed against GitHub source revision `cc7c29da55db442cc65f943542a23da670c82814`.

## Present in the repository

| Artifact | Purpose |
|---|---|
| [Original source recording](../audio/dry.wav) | Input recording used for the offline sweep |
| [Exported dry reference](../audio/offline-results/dry.wav) | Bypassed WAV exported by the renderer |
| [0 dB](../audio/offline-results/gain_0dB.wav), [12 dB](../audio/offline-results/gain_12dB.wav), [24 dB](../audio/offline-results/gain_24dB.wav), [36 dB](../audio/offline-results/gain_36dB.wav) | Same input processed at four gain settings |
| [levels.csv](../audio/offline-results/levels.csv) | Input and render peak/RMS, format, frames, and full-scale counts |
| [Audio README](../audio/README.md) | Capture equipment, renderer settings, and reproduction procedure |
| [Compatibility transcript](../compatibility-test-results.txt) | Historical temporary-harness results, not a full JUCE test run |

The audio evidence commit is `cc7c29da55db442cc65f943542a23da670c82814`. The exact local build identifier used to generate the audio was not captured. The preceding high-gain code revision is a source reference, not proven binary provenance.

The exported dry and processed comparisons are 48-second, 44.1 kHz, stereo, 24-bit PCM files. Do not infer the original Studio One source export's bit depth from the renderer's 24-bit output. The earlier inspected `dry(1).wav` was the exported reference.

## Add when available

- A new target-machine processor test transcript, with exit status and source/build metadata.
- An actual device latency CSV copied from the app's displayed log path.
- The filled live-test row from [TEST_PLAN.md](../docs/TEST_PLAN.md).
- Final slides, poster PDF, and recorded demonstration, or stable links in the submission.
- A final Release package manifest and the result of launching the packaged binary.

These items have no invented placeholder results. A prepared poster and slides exist outside this repository; their final copies still need to be placed in the chosen submission location. A demonstration was recorded according to the developer but has not been reviewed as audio in this documentation pass.

## Capture build metadata

Run before a new test/render, from the actual checkout used to build:

```powershell
New-Item -ItemType Directory -Force .\evidence | Out-Null
git rev-parse HEAD | Set-Content .\evidence\source-revision.txt
git status --short | Set-Content .\evidence\working-tree.txt
cmake --version | Set-Content .\evidence\cmake-version.txt
```

Add OS, interface/driver, compiler, architecture, build type, and date to a small run note. Review `working-tree.txt` for uncommitted DSP changes and unrelated local paths before submitting it. A commit hash without working-tree context does not prove what binary ran.

Rebuild before capturing a new result. See the test plan for commands. The project ignores new WAV files by default; deliberately selected recordings already tracked by Git remain tracked.

## Interpretation

Peak/RMS values demonstrate signal levels, sine tests demonstrate harmonic distortion, listening evaluates tone, and device logs report a driver estimate. None substitutes for the others. Stronger claims about CPU load, dropout-free operation, or physical latency require the corresponding measurements.
