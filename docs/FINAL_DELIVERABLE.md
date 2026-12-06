# Final deliverable and submission checklist

## MVP Completion

| MVP requirement | Final outcome | Evidence and limitations |
|---|---|---|
| Standalone guitar amplifier simulator | Implemented in C++ using JUCE. Processes live guitar input from an audio interface. | Application screenshots, recorded demonstration, and live guitar testing. |
| Adjustable gain and distortion | Implemented with three soft-clipping stages, interstage filtering, and 4× oversampling. | Passing DSP tests and recorded comparisons at 0, 12, 24, and 36 dB gain. |
| Bass, mid, treble, presence, and output controls | Implemented in the graphical interface. | Application demonstration and documented processing architecture. |
| Audio-device configuration | Implemented device, sample-rate, buffer-size, and input-channel selection. | Application audio-settings interface and recorded device configurations. |
| Usable low-latency operation | Live guitar use demonstrated. Driver-reported latency was logged at different buffer sizes. | Earlier Volt ASIO results were 9.91 ms at 128 samples and 27.60 ms at 512 samples, both at 44.1 kHz. These predate the oversampling update, which adds 32 samples of FIR delay. Physical round-trip latency remains unmeasured. |
| Stable processing | Automated checks passed for the tested signals and settings. | `evidence/windows-dsp-tests.txt`. A sustained CPU/dropout test matrix remains incomplete. |
| Windows and macOS support | Application builds and runs were achieved during development on both platforms. | Final Release-package verification must be identified separately for each platform; development builds do not establish final distribution readiness. |
| User and developer documentation | Completed documentation covering setup, controls, builds, architecture, testing, and evidence. | Root README and guides in `docs/`, plus `audio/README.md` and `evidence/README.md`. |
| Project demonstration | Recorded demonstration and presentation materials prepared. | Final video, slides, and poster accompany the submission. |

### Scope changes and remaining limitations

The initial single-stage distortion sounded muddy and harsh during guitar
testing. Development expanded the DSP to three clipping stages with filtering
and oversampling to improve high-gain clarity. Automated tests and offline WAV
rendering were added to support repeatable validation.

Physical round-trip latency, a sustained CPU/dropout matrix, and final
Release-package verification on both platforms remain incomplete or
undocumented. Cabinet impulse responses, a noise gate, presets, and additional
effects remain future work.

## Scope

The final software deliverable is the standalone Amp Sim application, its source, instructions for users/developers, and evidence of operation. This checklist reflects the supplied COMP/IT 491/499 guideline, which also calls for a printed showcase poster, booth presentation, and webpage. Exact Canvas uploads, deadlines, and department branding requirements come from the current course assignment/showcase email.

The working feature set includes three-stage distortion, 4x oversampling, fixed voicing, tone controls, meters, bypass, device settings, driver-latency logging, automated processor tests, and offline WAV comparisons. Cabinet IRs, a gate, presets, and effects are future work.

## Current readiness

| Item | Current status |
|---|---|
| Source and audio evidence on GitHub | Verified at `cc7c29da55db442cc65f943542a23da670c82814` |
| Root README and current documentation | Supplied in this documentation update; copy and commit |
| Automated DSP tests | Earlier Windows run passed; capture a new final candidate run |
| Live guitar tone | Developer reported improved clarity at high gain |
| Poster | Draft available, 48 inches wide by 36 inches tall; review and print |
| Slides and recorded demo | Developer prepared them; verify final playback and submit/link copies |
| Showcase webpage | Draft at `docs/index.html`; publication remains a separate step |
| Release executable / app bundle | Build, package, and launch verification remain to do |
| Long-duration CPU/dropout check | No completed final matrix documented |
| Physical round-trip measurement | Not measured; explicitly disclose |

The existing `MILESTONES.md` is an early week-based scaffold, not the original dated milestone submission. Preserve it as history. In a final report, compare against the actual submitted dated plan and explain missed dates rather than treating this checklist as that plan.

## 1. Commit the reviewed documentation

Extract the update outside the repo and copy the contents of `repo-files/` into the project root. Three existing files are replaced: `docs/ARCHITECTURE.md`, `docs/TEST_PLAN.md`, and `audio/README.md`. The source, CMake configuration, WAVs, and original milestone/source notes are not replaced.

```powershell
git diff --stat
git diff -- docs/ARCHITECTURE.md docs/TEST_PLAN.md audio/README.md
git status --short
git add README.md docs/BUILD.md docs/USER_GUIDE.md docs/ARCHITECTURE.md docs/TEST_PLAN.md docs/FINAL_DELIVERABLE.md docs/index.html docs/assets/application.png evidence/README.md audio/README.md
git commit -m "Add final user and developer documentation"
git push
```

The update is based on the reviewed revision above. Merge with any later local edits rather than overwriting them blindly. The package does not commit or publish anything by itself.

## 2. Build and test the final candidate

Use [BUILD.md](BUILD.md) for prerequisites and the correct developer shell. Run:

```sh
cmake --preset release
cmake --build --preset release
ctest --test-dir build/release --output-on-failure --verbose
```

Capture the actual test output, source revision, and working-tree state as described in [TEST_PLAN.md](TEST_PLAN.md) and [evidence/README.md](../evidence/README.md). Run the GUI and complete a short routing/control smoke check, followed by the timed primary-configuration check if time allows. Document the actual duration and observations.

Do not rerun unrelated experiments or add optional DSP features immediately before submission. Record known limitations honestly if a performance matrix or loopback measurement is incomplete.

## 3. Assemble the package

A practical submission folder is:

```text
Amp-Sim-Final/
  README.md
  docs/
  evidence/
  audio/
  source/                 # Git source snapshot or a text file linking the final commit
  application/
    Windows/              # If a Windows binary is supplied
    macOS/                # If a macOS bundle is supplied
  presentation/
    slides.pdf
    poster.pdf
    demo.mp4
  BUILD-INFO.txt
```

This is a layout to assemble, not a claim those files already exist. The documentation update alone is not a complete runnable application package. Keep build caches and temporary CTest folders out of the submission. The source can be a Git archive/checkout or the exact commit URL if the submission rules permit a link. `git archive` contains committed files only. GitHub contains sizeable audio files, so allow download time.

For Windows, use the contents of `build/release/AmpSim_artefacts/Release/`, plus `build/release/AmpSimOffline.exe` if including the console tool. Keep any required companion runtime DLLs with the program. A copied executable is not an installer. Check it on the target machine and include any redistributable requirement in `BUILD-INFO.txt`.

For macOS, package the complete `Amp Sim Capstone.app` from the Release artefacts directory, not just the executable inside it. Preserve the bundle with Finder compression or `ditto -c -k --sequesterRsrc --keepParent`. This project does not provide a notarized installer. Record target-machine launch results rather than claiming general distribution readiness.

In `BUILD-INFO.txt`, record source commit, uncommitted changes if any, date, OS/architecture, compiler, CMake, JUCE version, build type, tests, interface/driver, and package-launch result. Include third-party dependency/license notices available from the build. No new project license is selected by this documentation update.

## 4. Publish the showcase webpage

Preview `docs/index.html` locally in a browser. It links to repository documentation and the real-guitar files. It does not embed an unprovided video or claim a download exists.

To publish on GitHub Pages, after committing the files, select the repository's Pages deployment source for the `main` branch and `/docs` folder if that option is available to the account. Wait for deployment and open the resulting URL. Verify it before printing a QR code. This update does not enable Pages or publish on your behalf. If the current repository's Pages controls differ, use GitHub's current Pages instructions linked from that settings screen.

Add stable links to the final slides, poster, and demo once uploaded. Keep the GitHub repository URL as a fallback. Use the department-provided instructions for title, affiliation, advisor credit, and any logo.

## 5. Final submission check

- [ ] Final code/docs pushed; `git fetch origin` and `git status` show the expected branch state.
- [ ] Final source commit URL copied to the submission.
- [ ] Packaged app launched and basic routing/controls checked on the demo machine.
- [ ] Actual final test output and device log attached, or missing evidence disclosed.
- [ ] Live-test duration and any glitches recorded without invented results.
- [ ] Audio files, settings, and CSV are accessible.
- [ ] Slides and demo play with audible processed guitar and have a separate video backup.
- [ ] Poster dimensions/orientation and any advisor/department details checked before printing.
- [ ] Showcase webpage published and opened from another device.
- [ ] Final report, if separately required, matches the instructor's format and original dated milestones.
- [ ] Files uploaded to the assignment and submission confirmation checked.
