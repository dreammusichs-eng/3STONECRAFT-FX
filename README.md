# TONECRAFT FX

An original, open-source JUCE VST3/Standalone audio effect prototype.

## Current prototype
- VST3 and Standalone targets.
- Stereo/mono host input processing.
- Selectable Clean, Stutter, Tape-colour, Throw delay, Doubler and Demon saturation modes.
- Mix, feedback, rate and drive controls.
- WAV/AIFF/FLAC/OGG import through JUCE basic audio formats.
- Optional imported audio playback mixed into the DAW input.
- Basic parameter state persistence.

## Important status
This is an **early engineering prototype**, not a ToneDraw-equivalent release.
The waveform drawing is currently a visual placeholder. Region-aware per-slice processing,
accurate waveform display, host tempo sync, sample-accurate file playback, reverse/throw
automation, undo/redo, preset management and full state restoration are planned next.
The Stutter implementation is experimental and should be auditioned at low monitoring
levels; it is not yet a production-grade transient-safe loop engine.

## Build (Windows)
1. Install Visual Studio 2022 with **Desktop development with C++**.
2. Install CMake (3.22+) and Git.
3. Clone this repository and run:
   ```powershell
   cmake -S . -B build -A x64
   cmake --build build --config Release
   ```
4. The first configure downloads JUCE 8.0.6 via CMake FetchContent.
5. Find the VST3 under `build/TONECRAFT_FX_artefacts/Release/VST3/`.
6. Copy `TONECRAFT FX.vst3` to your VST3 folder, then rescan plugins in FL Studio.

## GitHub
Create a repository named `TONECRAFT-FX`, upload the project files, then clone it locally.
Do not commit generated build folders.

## Roadmap
- Phase 1: buildable plugin shell and basic DSP prototype.
- Phase 2: true imported-file waveform and draggable region selection.
- Phase 3: independent effect chains per region, non-destructive preview and bounce.
- Phase 4: host sync, automation, presets, undo/redo and release testing.

## License
MIT for this original project code. JUCE is a separate dependency and remains under its
own license; review JUCE's current licensing terms before distributing binaries.
