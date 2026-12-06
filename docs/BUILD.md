# Build and launch

## Requirements

| Requirement | Details |
|---|---|
| CMake | 3.25+ for the repository's version-6 presets |
| Build system | Ninja, used by both presets |
| Language | C++17 |
| Windows | Visual Studio 2022 C++ build tools and Windows SDK |
| macOS | Xcode command-line tools |
| Dependency | JUCE 9.0.1, downloaded by CMake FetchContent |
| Live input | An audio interface, suitable driver, and guitar |

`CMakeLists.txt` declares 3.22 as its minimum, but the committed preset schema requires 3.25. Install 3.25+ when following these commands. See [CMake 3.25 release notes](https://cmake.org/cmake/help/v3.26/release/3.25.html).

## Get the source

```sh
git clone https://github.com/jcrussell617/Amp-Sim.git
cd Amp-Sim
```

The commands below run from that root. Avoid moving a configured `build/` folder between directories or machines.

## Windows

Use **Developer PowerShell for VS 2022**, with a compiler architecture matching an existing CMake cache. For a new build, an x64 developer environment is suitable. Ordinary PowerShell may work only if the compiler and SDK environment is already initialized.

```powershell
cmake --preset debug
cmake --build --preset debug
ctest --test-dir build/debug --output-on-failure --verbose
& ".\build\debug\AmpSim_artefacts\Debug\Amp Sim Capstone.exe"
```

For the user's Desktop checkout:

```powershell
Set-Location "$env:USERPROFILE\Desktop\Amp-Sim"
```

If the compiler cannot find standard headers such as `algorithm`, `limits.h`, or `windows.h`, check the Visual Studio developer environment and installed SDK before editing application code. Keep the compiler architecture consistent with the configured build.

## macOS

```bash
cmake --preset debug
cmake --build --preset debug
ctest --test-dir build/debug --output-on-failure --verbose
open "build/debug/AmpSim_artefacts/Debug/Amp Sim Capstone.app"
```

For the user's existing Mac checkout, use `cd ~/Desktop/amp-sim-capstone` first. Permit microphone/audio-input access when macOS requests it.

## Release candidate

Both platforms use:

```sh
cmake --preset release
cmake --build --preset release
ctest --test-dir build/release --output-on-failure --verbose
```

Launch the Release GUI using `build/release/AmpSim_artefacts/Release/` instead of the Debug path. The standalone console tools are `build/release/AmpSimTests[.exe]` and `build/release/AmpSimOffline[.exe]`. The Ninja presets are single-configuration builds.

Release packaging is described in [FINAL_DELIVERABLE.md](FINAL_DELIVERABLE.md). A successful build does not prove audio routing or sustained real-time performance. Verify the actual packaged executable on the target machine.

## Recover from a moved checkout or changed compiler

With CMake 3.25+, run this from the correct source directory and developer environment:

```sh
cmake --fresh --preset debug
cmake --build --preset debug
```

This regenerates the selected build's CMake cache. Source files and recordings remain outside that cache. Use the Release preset if its cache is the one affected. Do not commit `build/` or CMake cache files.

## Optional targets

Tests and the offline tool default to enabled through `AMP_SIM_BUILD_TESTS` and `AMP_SIM_BUILD_OFFLINE_TOOL`. To build just the processor tests or renderer:

```sh
cmake --build --preset debug --target AmpSimTests
cmake --build --preset debug --target AmpSimOffline
```

`ninja: no work to do` means the target is already built. It is not a test result.
