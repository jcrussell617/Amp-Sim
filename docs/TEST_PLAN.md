# Validation plan and evidence status

The project combines automated signal tests, repeatable offline WAV renders, and live listening. Each supports a different claim. This document records what is known and leaves unperformed checks open.

## Evidence status

| Claim | Evidence | Status / limit |
|---|---|---|
| Processor tests execute successfully | Developer-supplied Windows console output ends with `All AmpProcessor tests passed` | Observed for that run; no final Release-run transcript yet |
| Gain increases harmonic distortion | 200 Hz sine sweep, -20 dBFS peak, harmonics 2-9 | Observed at 44.1 and 48 kHz |
| Oversampling suppresses a selected alias | Oversampled/raw 13 kHz amplitude ratio `4.4768e-06` | One signal/frequency, not an overall alias score |
| Real guitar can pass through the processor | Committed 48-second input and gain renders, plus developer listening | Offline evidence and subjective feedback |
| Low-buffer configuration was responsive | Earlier device logs and developer experience | Driver reports, not a physical loopback |
| Final Release package works on a target machine | Package launch and smoke check | Pending |
| Sustained CPU/dropout behavior is characterized | Timed matrix with CPU, duration, and glitches | Pending |
| Physical round-trip latency is known | Physical cable loopback measurement | Not measured |

Earlier Windows and macOS builds have run during development. That does not certify the current Release package on both platforms. `compatibility-test-results.txt` documents an earlier temporary harness, not a full JUCE build or a replacement for current machine test output.

## Repeat automated tests

From the repo root:

```sh
cmake --preset debug
cmake --build --preset debug --target AmpSimTests
ctest --test-dir build/debug --output-on-failure --verbose
```

CTest must finish with a summary. If it returns without one, run the executable directly. Windows PowerShell capture:

```powershell
New-Item -ItemType Directory -Force .\evidence | Out-Null
& ".\build\debug\AmpSimTests.exe" 2>&1 |
    Tee-Object -FilePath ".\evidence\windows-dsp-tests.txt"
$testResult = $LASTEXITCODE
if ($testResult -ne 0) { throw "AmpSimTests failed with exit code $testResult" }
```

macOS capture (bash/zsh):

```bash
set -o pipefail
mkdir -p evidence
./build/debug/AmpSimTests 2>&1 | tee evidence/macos-dsp-tests.txt
```

For a Release candidate use `release`/`build/release` and distinct transcript filenames. Save source revision, local changes, OS, compiler, CMake version, date, and build type with the run. Do not present a copied old transcript as a new test.

### Coverage

The suite checks soft-clip symmetry and silence, finite samples at extreme settings, Output scaling, identical stereo inputs, common rates, distortion progression and input sensitivity, relative voicing, channel isolation, state reset, oversampler unity response and delay, one alias component, and consistency across whole-buffer versus 137-frame chunks of a 4097-frame signal. It does not exhaust all EQ responses, parameter automation, driver/device behavior, or CPU load.

### Previously observed distortion results

| Gain | THD at 44.1 kHz | THD at 48 kHz |
|---|---:|---:|
| 0 dB | 0.00845% | 0.00863% |
| 12 dB | 4.72228% | 4.71945% |
| 24 dB | 31.5929% | 31.5864% |
| 36 dB | 37.7874% | 37.7696% |

Conditions: 200 Hz sine, -20 dBFS peak input, neutral EQ. THD is the root-sum-square amplitude of measured harmonics 2-9 divided by the fundamental. Distortion is intentional. These values establish a response trend, not tone quality.

## Repeat the real-guitar render

See [audio/README.md](../audio/README.md) and [USER_GUIDE.md](USER_GUIDE.md). Compare the committed dry performance with fresh gain 0/12/24/36 dB renders. Preserve original output levels in evidence. Volume-matched demo copies must be separate and labeled.

The supplied CSV reports zero samples at or above full scale in all renders. At 36 dB gain the peak is -10.857 dBFS and RMS is -13.976 dBFS. These are pre-encoding floating-point levels. They do not prove an unclipped capture path or establish THD from a musical performance.

## Latency interpretation

Earlier Volt ASIO driver reports at 44.1 kHz were:

| Buffer | Reported input + output latency |
|---|---:|
| 128 samples | 9.91 ms |
| 512 samples | 27.60 ms |

Treat these as earlier observations until the original CSV is archived with the final submission. Do not attribute them to a new run. Log current settings with **Log Latency** and copy the exact `latency-high-gain.csv` from the path shown in the app tooltip.

The new FIR pair contributes 32 samples: 0.726 ms at 44.1 kHz or 0.667 ms at 48 kHz. This is separate from the driver sum and excludes other frequency-dependent filter delay. Neither the device log nor offline rendering measures physical round trip.

## Final live checks

For each configuration actually tested, record a row. A practical target is 10-15 minutes of playing on the primary demo configuration. Record the actual duration even if shorter. Use a Release build for the final performance check.

| OS / interface / driver | Rate | Buffer | Build / source | Minutes | CPU measure and scope | Dropouts / clicks | Reported I/O ms | Notes |
|---|---:|---:|---|---:|---|---|---:|---|
| Not yet recorded | | | | | | | | |

Check Input 1/2 routing, bypass, every knob, silence/noise, rapid gain/EQ changes, and rate/buffer changes. Do not fill rows from expected behavior. CPU percentages must name the tool and whether they are process or system measurements. Glitch observations are manual unless an actual counter is used.

A separate physical loopback test, if performed, must document cable routing, device/driver, rate, buffer, alignment method, and whether the DSP path is included. Keep that measurement separate from driver reports.
