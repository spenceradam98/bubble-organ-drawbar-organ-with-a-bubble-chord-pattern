# Bubble Organ

A drawbar organ built for dub and reggae rhythm parts. Hold a chord and it plays the offbeat skank or the rolling "bubble" in time with the host; let go and it stops. The downbeat stays clear for the bass and kick, and a second output carries a dry, band-limited copy of the organ to feed a spring reverb.

- **Drawbars:** nine bars at 16', 5 1/3', 8', 4', 2 2/3', 2', 1 3/5', 1 1/3' and 1', 0 to 8 like the real thing (3 dB a notch), with tempered tonewheel ratios.
- **Percussive click:** key-contact click on every hit, plus a second or third harmonic percussion that retriggers on each bubble hit.
- **Bubble pattern generator:** Offbeat, Skank 2 & 4, Double Pulse, Bubble, Steppers, Half Drop and a Custom 16-step pattern you click in. Rate (8ths, 16ths, 32nds), gate, swing (50 to 75%) and accent. The sustain pedal latches the chord.
- **Auto-mute on the downbeat:** skips hits and ducks the organ on beat 1, beats 1 and 3, or every beat, for a 1/32, 1/16 or 1/8 window.
- **Spring-ready dry output:** plugin output 2 ("Spring Send") is the dry organ in mono with its own low and high cut and level, before the drive and chorus. "Accents only" sends just the hard hits.
- Drive, tone and chorus on the main output, 16 factory presets, user presets, four UI themes, an on-screen keyboard, and a **DRAG MIDI** button that drags the pattern on your last chord into the DAW as a 4-bar clip.

With the host stopped (and in the standalone app) the bubble runs on its own clock at the Free BPM, and the first hit lands on the key press. See `docs/DESIGN.md` for how it works.

![Themes](docs/screenshots/themes.png)

## Build

CI (`.github/workflows/build.yml`) builds universal macOS (11+) VST3 + AU + standalone and Windows x64 VST3 + standalone. It runs the engine tests and makes a `.pkg` and a `Setup.exe`, and on `main` or a `v*` tag publishes both to a GitHub Release.

```
cmake -B build -DCMAKE_BUILD_TYPE=Release            # fetches JUCE 8.0.4
# or: cmake -B build -DJUCE_DIR=/path/to/JUCE
cmake --build build --config Release
ctest --test-dir build                                # engine tests
```

macOS builds target macOS 11+ universal (Intel + Apple Silicon). No AVX2 or other `-march` flags are used: the DSP is scalar C++. Windows builds use the static runtime.

Layout: `Source/engine` is plain C++ with no JUCE (voices, patterns and the step clock, the engine, presets), with tests in `tests/`. `Source/plugin` is the JUCE wrapper, the editor and the themes. `tools/Snapshot.cpp` (`-DBUBBLEORGAN_BUILD_SNAPSHOT=ON`) renders the screenshots and smoke-tests the processor and the built VST3.

User presets are `.bopreset` files in `~/Library/Application Support/Bubble Organ/Presets` (macOS) or `%APPDATA%\Bubble Organ\Presets` (Windows).

### Using the spring send

In most hosts the second output shows up as an extra stereo output ("Spring Send") on the instrument track. Route it to a bus with your spring reverb on it at 100% wet. In Logic, load the multi-output version of the instrument. If your host ignores the second output, the main output still has everything.
