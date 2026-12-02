# Mozart

A Windows-first modular music workstation combining a piano roll, reusable MIDI patterns, layered arrangement, automation and VST3 instruments.

## Build
Install Visual Studio 2022 with Desktop development with C++ and CMake, plus Git.
```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
Executable: build/Mozart_artefacts/Release/Mozart.exe.
JUCE 8.0.8 is fetched at configure time. Review JUCE and third-party plugin licensing before distribution.

## First prototype
Four layers, four reusable one-bar patterns per layer, eight-bar loop, overlapping clips, ghost notes, volume automation, built-in synth and serial filter/drive/gain effects. Click to add notes/clips, right-click to remove, select a layer and pattern to edit. Load an installed VST3 instrument on a layer using the file picker. Native plugin support requires Windows testing. Projects save notes, effects and automation, but not VST state. Freeform graphs, arbitrary track lengths, MIDI import/export and audio export are future work.

Core-only build: `cmake -S . -B build-core -DMOZART_NATIVE=OFF`, then build and run ctest. Do not treat this prototype as production-ready; graph editing and plugin processing are not yet fully real-time safe.
