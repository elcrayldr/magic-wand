# CRAY LDR — PLACEBO WIZARD

**THE ULTIMATE CLIENT SATISFACTION PROCESSOR**

A Windows x64 VST3 audio plugin built with **JUCE 8.0.6**, **C++17**, and **CMake** for studio sessions where clients repeatedly ask for *"more brightness"*, *"more punch"*, *"more warmth"*, or *"make it sound more professional"*.

---

## Core Audio Guarantee

**PLACEBO WIZARD never modifies your audio.**

- **Bit-exact transparent pass-through**: Output samples are 100% identical to input samples.
- **Zero DSP**: No gain changes, EQ, compression, saturation, filtering, limiting, delay, modulation, or resampling.
- **Zero latency**: Reports `0` samples of latency to the host.
- **Real-time safe**: No memory allocations, file I/O, or blocking locks inside `processBlock`.
- **Mono & Stereo**: Supports 44.1 kHz, 48 kHz, 88.2 kHz, and 96 kHz (and arbitrary host sample rates).

---

## Interface & Controls

### Visual-Only Faders (0–100%, Default 50%)
All faders are registered DAW-automatable parameters via `AudioProcessorValueTreeState` and save/restore with your DAW project, while remaining strictly visual-only:

- **BRIGHTNESS**
- **PUNCH**
- **WARMTH**
- **PRESENCE**
- **AIR**

Moving any fader causes the animated wizard to smoothly aim its wand toward that fader, cast a glowing arcane light trail, illuminate the control, and emit golden particles.

### Spell Buttons (Visual-Only)
- **REPAIR MIX**: The wizard raises the wand, forms a golden rune circle, and casts a sweeping spell across the console.
- **MORE PROFESSIONAL**: Illuminates the interface with a luxurious golden aura and soundless harmonic shimmer.
- **MASTER MAGIC**: Charges arcane energy at the wand tip, unleashes a full-interface spell shockwave, illuminates all faders, and fills the studio with golden particles.
- **CLIENT SATISFACTION**: Displays a glowing **"CLIENT SATISFIED"** confirmation banner with celebratory sparkles.

### Metering
- Accurate **INPUT** and **OUTPUT** peak meters with smooth visual ballistics and peak hold, reflecting the unchanged signal level.

---

## Building on Windows (x64)

### Prerequisites
- Windows 10/11 (x64)
- Visual Studio 2022 (with *Desktop development with C++*)
- CMake 3.22 or newer
- Git (for fetching JUCE 8.0.6 automatically via CMake `FetchContent`)

### Configure, Build & Test
```powershell
cmake -S PLACEBO-WIZARD -B build -G "Visual Studio 17 2022" -A x64 -DPLACEBO_WIZARD_BUILD_TESTS=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

*(Optional)* If you already have JUCE 8.0.6 cloned locally, pass `-DJUCE_DIR=C:/path/to/JUCE`.

### Build Outputs
- **VST3**: `build/PlaceboWizard_artefacts/Release/VST3/CRAY LDR - PLACEBO WIZARD.vst3`
- **Standalone**: `build/PlaceboWizard_artefacts/Release/Standalone/CRAY LDR - PLACEBO WIZARD.exe`
- **Tests**: `build/PlaceboWizardTests_artefacts/Release/PlaceboWizardTests.exe`

---

## Installation (FL Studio & Cubase)

1. Copy `CRAY LDR - PLACEBO WIZARD.vst3` into your system VST3 folder:
   ```text
   C:\Program Files\Common Files\VST3\
   ```
2. Rescan plugins in **FL Studio** (*Options -> Manage Plugins -> Find installed plugins*) or **Cubase** (*Studio -> VST Plug-in Manager -> Rescan*).
3. Insert **CRAY LDR - PLACEBO WIZARD** on your master bus or vocal chain and let the client watch the magic happen.

---

## GitHub Actions CI

The workflow at `.github/workflows/build.yml` automatically configures, builds the Windows x64 VST3 & Standalone targets, runs `ctest` pass-through verification tests, and uploads the `.vst3` bundle as a build artifact.

---

## License

Copyright © CRAY LDR. All rights reserved.
