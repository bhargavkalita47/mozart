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

## v0.2 — Patch workspace
Four layers, four reusable one-bar patterns per layer, eight-bar loop, overlapping clips, ghost notes, volume automation, built-in synth and an eight-node stereo audio patch with branching and summing. Click to add notes/clips, right-click to remove, select a layer and pattern to edit. Load an installed VST3 instrument on a layer using the file picker. Native plugin support requires Windows testing. Projects save notes, effects and automation, but not VST state. Drag notes to move, drag their right edges to resize, use Delete to remove selected notes. Drag arrangement clips to move them. Tab or Expand opens the large patch workspace. Drag nodes by their bodies and connect outputs to inputs; right-click ports to remove all cables at that port; right-click filter/drive/gain bodies to bypass. Duplicate/cyclic routes are rejected. Disconnected output is silent. Graph positions and cables are saved, and older projects can be opened. Arbitrary node creation, MIDI/modulation cables, unrestricted tracks and patterns, MIDI import/export and audio export are future work.

Core-only build: `cmake -S . -B build-core -DMOZART_NATIVE=OFF`, then build and run ctest. Do not treat this prototype as production-ready; graph editing and plugin processing are not yet fully real-time safe.
