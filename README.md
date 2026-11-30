# CRAY LDR — PLACEBO WIZARD

**THE ULTIMATE CLIENT SATISFACTION PROCESSOR**

A Windows x64 VST3 built with **JUCE 8.0.6**, **C++17**, and **CMake**. It combines a theatrical wizard interface and four animated random-preset buttons with five deliberately restrained tone controls.

---

## Audio Processing

The plugin is no longer a pure placebo: its five faders apply subtle EQ around a neutral midpoint.

- **50% = neutral**: the processor bypasses the filters and passes samples through bit-identically.
- **BRIGHTNESS**: high shelf at 5.2 kHz, up to ±1.5 dB.
- **PUNCH**: broad peak at 105 Hz, up to ±1.0 dB.
- **WARMTH**: low shelf at 155 Hz, up to ±1.5 dB.
- **PRESENCE**: broad peak at 3.2 kHz, up to ±1.5 dB.
- **AIR**: high shelf at 12 kHz, up to ±1.0 dB.
- Parameter changes are smoothed over approximately 30 ms to reduce zipper noise.
- **Zero reported latency**; mono and stereo layouts are supported.

The maximum settings are intentionally restrained. BRIGHTNESS changes the upper spectrum; lowering it darkens the sound rather than adding bass. WARMTH is the control that adjusts low-frequency body.

## Interface & Controls

### Tone Faders (0–100%, Default 50%)
All faders are DAW-automatable parameters and save/restore with the project. The five lower controls affect the audio using the ranges above.

### Spell Buttons
- **REPAIR MIX**
- **MORE PROFESSIONAL**
- **MASTER MAGIC**
- **CLIENT SATISFACTION**

Each button animates all five faders toward a newly generated random setting over 0.72 seconds. The resulting fader positions also change the tone. The random range avoids the extreme ends of the controls.

### Metering
Accurate INPUT and OUTPUT peak meters. INPUT measures before EQ; OUTPUT measures after EQ.

---

## Building on Windows (x64)

### Prerequisites
- Windows 10/11 (x64)
- Visual Studio 2022 (with *Desktop development with C++*)
- CMake 3.22 or newer
- Git (for fetching JUCE 8.0.6 automatically via CMake FetchContent)

### Configure, Build & Test
\`\`\`powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DPLACEBO_WIZARD_BUILD_TESTS=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
\`\`\`

(Optional) If JUCE 8.0.6 is already cloned locally, pass -DJUCE_DIR=C:/path/to/JUCE.

### Build Outputs
- **VST3**: build/PlaceboWizard_artefacts/Release/VST3/CRAY LDR - PLACEBO WIZARD.vst3
- **Standalone**: build/PlaceboWizard_artefacts/Release/Standalone/CRAY LDR - PLACEBO WIZARD.exe
- **Tests**: build/PlaceboWizardTests_artefacts/Release/PlaceboWizardTests.exe

## Installation (FL Studio & Cubase)

1. Copy the VST3 bundle into C:\\Program Files\\Common Files\\VST3\\.
2. Rescan plugins in FL Studio or Cubase.
3. Insert the plugin on a track or bus and compare the faders at 50% against the adjusted settings.

## GitHub Actions CI

The workflow configures and builds the Windows x64 VST3 and Standalone targets, runs the test suite (neutral bit-exact bypass, five active tone controls, and state persistence), and uploads the VST3 bundle as an artifact.

## License

Copyright © CRAY LDR. All rights reserved.
