# Mozart 0.3 — Studio
Windows-first native modular music workstation built on JUCE. Build with Visual Studio 2022 C++ Desktop tools, CMake and Git:
    cmake -S . -B build -A x64
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure
Executable: build/Mozart_artefacts/Release/Mozart.exe. Core only: configure with -DMOZART_NATIVE=OFF.

## Workflow
- Four layered tracks, four one-bar patterns per track, eight-bar arrangement, overlapping clips, drag/resize notes, velocity, ghost notes, mute/solo, tempo and volume automation.
- Space plays/stops; Tab expands the patch. Drag audio cables from output to input; right-click a port disconnects it. Right-click filter/drive/gain nodes to bypass. Cyclic routes are rejected.
- Sound / FX: twelve built-in instruments, import local SF2 files via TinySoundFont, pick a SoundFont preset, load an installed VST3 instrument, open envelope and mixer/effects controls, or add three serial stereo VST3 effects per track. Effects follow the patch and the built-in rack. The rack includes tempo-synced delay, simple damped feedback ambience, chorus, bit reduction, compression and pan.
- MIDI import copies notes from the first bar into the selected pattern; MIDI export writes the full arrangement. WAV export renders one eight-bar pass at the current device sample rate, stereo 24-bit, with no extra tail.
- Save/open .pw files: existing project data plus appended XML for synth settings, soundfont paths/presets and VST3 descriptions/state. Missing external assets fall back to the built-in synth or empty FX slot. Older project files still open.
- Install external VST3 plugins separately; no third-party plugin binaries or soundbanks are bundled. Links below.
- Limitations: fixed track/pattern counts and patch node types; no arbitrary modulation cables, plugin parameter automation, CLAP, audio clip editing, latency compensation, or crash isolation. Native plugins run in-process. WAV export is synchronous; large projects/plugins may take time. Audio thread uses a nonblocking lock and may drop audio during edits. Test actual hardware, plugins and project recovery before production use.

## Open source
JUCE 8.0.8 (AGPL/commercial): https://github.com/juce-framework/JUCE
TinySoundFont (MIT, pinned commit): https://github.com/schellingb/TinySoundFont
Surge XT: https://surge-synthesizer.github.io/downloads/
Dexed: https://github.com/asb2m10/dexed
Airwindows: https://www.airwindows.com/vsts/
ChowDSP: https://github.com/Chowdhury-DSP
VSCO 2 CE samples: https://github.com/sgossner/VSCO-2-CE
Respect dependency and soundbank licenses; TinySoundFont license is in its upstream source. This is a development milestone, not a production-ready DAW.
