# Veit SynthZ
Synth that makes notes from human-voice tones (glottal pulse -> formant bank).
Instrument types (from your playlist clips): Bass, Fencer, A, Do C, SubOCT, Sub, Drone, Lead.

## Build the VST3 (needs internet for JUCE, a C++17 compiler, CMake)
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release
VST3 + Standalone land in build/VeitSynthZ_artefacts/ (and are copied to your VST3 folder).
Load it in FL Studio, pick an Instrument, and play/route MIDI. Use `demo/Veit_SynthZ_Key_Notes_detected.mid` for the notes from your FLAC.

## Test without JUCE
    g++ -O2 -std=c++17 tools/render_demo.cpp -o render && ./render demo

## Windows / macOS (FL Studio)
Push this folder to a GitHub repo; the included workflow (.github/workflows/build.yml) builds the
Windows and macOS VST3 and attaches them under Actions > Artifacts. Put the `Veit SynthZ.vst3` folder in
`C:\Program Files\Common Files\VST3`, then rescan plugins in FL Studio.
`build-linux/` holds a Linux x86_64 build.
