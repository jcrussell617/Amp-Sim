# User guide

## First session

1. Connect your guitar to an interface instrument input and connect headphones or monitors to the interface.
2. Launch the application. Open **Audio Settings** and select the interface's input and output. On Windows, use the interface's ASIO driver when available. On macOS, select the interface through the available audio-device controls.
3. Enable the required input/output channels. Choose the matching **Input 1** or **Input 2** in the amp view. That source is copied to both output channels.
4. Disable interface direct monitoring when you want to hear the processed path alone. Otherwise clean and processed audio can mix.
5. Start at 44.1 or 48 kHz. Try a 128- or 256-sample buffer if supported, and raise it if you hear dropouts. Actual available choices depend on the driver.
6. Begin with Gain at 12 dB, tone controls at 0 dB, and Output at -12 dB or lower. Adjust interface input gain so firm strumming leaves headroom. Increase application Gain to obtain more distortion.

## Controls

| Control | Range / initial value | Behavior |
|---|---|---|
| Gain | 0 to 36 dB / 12 dB | Drives all three soft-clipping stages harder |
| Bass | -12 to +12 dB / 0 dB | Low shelf around 120 Hz |
| Mid | -12 to +12 dB / 0 dB | Bell around 750 Hz |
| Treble | -12 to +12 dB / 0 dB | High shelf around 3.2 kHz |
| Presence | -12 to +12 dB / 0 dB | Bell around 4.5 kHz |
| Output | -60 to +6 dB / -12 dB | Scales the processed signal after distortion and filtering |
| Bypass | Initially off | Passes the selected dry input to both outputs |
| Audio Settings | Toggle | Shows device, channel, rate, and buffer controls |
| Log Latency | Button | Appends the current configuration and reported latency to CSV |

Gain changes how the signal enters clipping. The clipping curve itself remains fixed. The 0-36 dB label is not the total gain of the complete multi-stage processor.

Bypass also skips Output attenuation and all DSP filtering. It can therefore be louder than the processed sound. It does not add processing-delay compensation. Lower the listening level before comparing.

The meters display decaying sample-peak levels in dBFS. Orange indicates a stronger signal, not necessarily input clipping. Reduce interface gain if the dry recording or input reaches full scale. The application does not repair distortion already recorded upstream.

## Log latency

Open a working audio device, choose a rate/buffer size, and press **Log Latency**. Configuration changes also trigger a log entry. Check for the footer's `CSV saved` message.

The file is `latency-high-gain.csv` beneath JUCE's user application-data directory, in `AmpSimCapstone/`. Hover over the button for the exact path. Typical locations are:

- Windows: `%APPDATA%\AmpSimCapstone\latency-high-gain.csv`
- macOS: `~/Library/AmpSimCapstone/latency-high-gain.csv`

The footer reports input latency, output latency, their sum, and a separate oversampling FIR delay. At 44.1 kHz the FIR pair adds 32 samples, approximately 0.726 ms. These are driver reports and a calculated filter delay. The application does not perform a physical loopback measurement. See [TEST_PLAN.md](TEST_PLAN.md).

## Offline WAV comparisons

Build `AmpSimOffline` using [BUILD.md](BUILD.md). In PowerShell from the repository root:

```powershell
& ".\build\debug\AmpSimOffline.exe" --input ".\audio\dry.wav" ".\audio\offline-results-recheck"
```

On macOS:

```bash
./build/debug/AmpSimOffline --input ./audio/dry.wav ./audio/offline-results-recheck
```

The output folder must be new or empty. Inputs must be nonempty mono/stereo WAVs at 8-192 kHz. Exports retain input rate and channel count and use 24-bit PCM. The renderer writes a dry reference, gain 0/12/24/36 dB renders, and `levels.csv`. EQ is neutral and processed Output is -12 dB. These settings do not follow the GUI knobs. No volume matching occurs.

Use `--synthetic NEW_EMPTY_FOLDER` instead of `--input ...` for the built-in synthetic test signal. This is useful for a functional check but is not a guitar recording. The app itself has no record button. Use recording software to capture an input WAV.

## Troubleshooting

| Symptom | Check |
|---|---|
| No input meter movement | Interface selection, enabled channels, cable, Input 1/2, and OS input permission |
| Meter moves but no sound | Output device/channels, interface headphone level, and Output control |
| Clean sound mixed with distortion | Turn off interface direct monitoring and other monitoring applications |
| Clicks or dropouts | Increase buffer size and test the Release build |
| Muddy or harsh input even in bypass | Check recording levels and the upstream interface/guitar path |
| Offline input does not exist | Use `Get-ChildItem .\audio` and the exact filename. `.\audio` is relative to the repo; `\audio` is rooted on the current drive |
| Output directory error | Choose a new or empty directory, preserving prior evidence |
| CSV save failure | Check the displayed log path and folder permissions, then retry the button |

Cabinet IRs, a gate, presets, and plug-in hosting are not implemented. The tone is intentionally high gain, and high gain also amplifies background noise.
