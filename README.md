# CRAY LDR — PLACEBO WIZARD

**The Ultimate Client Satisfaction Processor**

A visual-only placebo VST3 for studio sessions. It presents five animated controls and magical spell buttons while leaving the audio signal untouched.

## Project location
The JUCE/CMake project is in [PLACEBO-WIZARD/](PLACEBO-WIZARD/).

## Build (Windows x64)
```powershell
cmake -S PLACEBO-WIZARD -B build -G "Visual Studio 17 2022" -A x64 -DPLACEBO_WIZARD_BUILD_TESTS=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

GitHub Actions runs the same build and tests on pushes and pull requests. The VST3 bundle is uploaded as a workflow artifact.

## Product behaviour
- BRIGHTNESS, PUNCH, WARMTH, PRESENCE and AIR are visual-only, automatable parameters.
- REPAIR MIX, MORE PROFESSIONAL, MASTER MAGIC and CLIENT SATISFACTION trigger visual spell animations.
- The wizard aims its wand at the fader being moved or the button being activated.
- Input/output meters display signal peaks.
- No EQ, dynamics, gain, saturation, delay, modulation or other audio processing is applied.

**Important:** a successful CI build and unit tests do not replace testing inside FL Studio and Cubase on the target studio PC.
