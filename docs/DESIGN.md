# Bubble Organ: design

Drawbar organ with a bubble pattern generator, for dub and reggae rhythm parts. JUCE 8 + CMake. VST3 + AU + Standalone, instrument.
macOS 11+ universal (scalar C++, no `-march`) and Windows x64 (static CRT).

## Buses

| Bus | Channels | Carries |
|---|---|---|
| Main (output 1) | stereo (mono allowed) | Organ through drive, tone, chorus, downbeat mute and output level |
| Spring Send (output 2) | stereo (mono allowed, can be disabled) | Dry organ, mono, low cut and high cut, send level, downbeat mute |

## Signal flow

```
MIDI keys --> held chord (+ sustain pedal latch)
                 |
   Bubble off: keys gate voices directly
   Bubble on:  host clock / free clock --> step clock (rate, swing) --> pattern step (rest / soft / hard)
                 --> skip if inside the downbeat mute window --> retrigger every held note for Gate x step
                 |
24 voices: 9 drawbar sines + key click + percussion harmonic, gate envelope
                 |
       +---------+----------------------------+
       |                                      |
 drive --> tone LP --> chorus            (accents only?) --> HPF --> LPF --> send level
       |                                      |
 x downbeat mute gain x output           x downbeat mute gain
       |                                      |
   Main out                              Spring Send out
```

## Voice (Source/engine/Voice.h)

- Nine sine "tonewheels" per note, one phase accumulator each, from a shared 4096-point table with linear interpolation.
  Ratios to the 8' are equal-tempered like a tonewheel generator: 5 1/3' and 2 2/3' are 2 cents flat of a pure fifth,
  1 3/5' is 13.7 cents sharp of a pure third. The test measures every footage within 0.5 cent.
- Drawbar positions 0..8 map to -3 dB per notch (8 = 0 dB, 0 = off). Drawbar moves are ramped across the block.
- Harmonics above 0.45 x fs are faded out and then dropped (no aliasing on high notes with the 1' bar).
- **Key click:** a band-passed noise burst (2.6 kHz + a little per note, 1.2 ms decay) when the gate opens, at 35% when it closes.
- **Percussion:** an extra 2nd (4') or 3rd (2 2/3') harmonic with its own exponential decay (Perc Decay = time to -40 dB).
  Unlike a tonewheel console it retriggers on every bubble hit, because that is what makes the chop speak.
- Gate envelope: 0.6 ms attack (the contacts close fast), exponential release (Release = time to -60 dB).
- Velocity sensitivity 0 (organ, the default) to 1.

## Bubble clock (Source/engine/Patterns.cpp)

- 16 steps per pattern. Rate: Half = 8th notes (pattern spans 2 bars), Normal = 16ths (1 bar), Double = 32nds (half a bar).
- Swing delays every odd step to `swing x pair length` (50% straight, 66% triplet, 75% dotted). The step times are a pure function
  of the musical position, so hits are sample-accurate, block-size independent (the test renders at 64, 512 and 1000 samples
  and compares) and survive transport jumps and loops.
- **Clock source:** the host's position when it is playing. When it is stopped (or in the standalone) a free clock runs at the
  host tempo if there is one, otherwise Free BPM. When a chord starts from silence the free clock jumps so the first audible hit
  of the pattern lands exactly on the key press.
- Each hit retriggers every held note for `Gate x step length`. Hard steps play at full level, soft steps at `1 - 0.65 x Accent`.
- The sustain pedal latches the chord, so the bubble keeps going with your hands off the keys.
- Turning Bubble off while a chord is held starts it sustaining; turning it on hands the chord to the pattern.

### Factory patterns

| Pattern | Steps (1 e & a, four beats) |
|---|---|
| Offbeat | `. . X .` on every beat |
| Skank 2 & 4 | `X` on beats 2 and 4 |
| Double Pulse | `. . X x` on every beat |
| Bubble | `. x X x` on every beat |
| Steppers | Offbeat, plus soft pickups into beats 3 and 1 |
| Half Drop | `. . X x` on beats 2 and 4 only |
| Custom | the 16 Step parameters (click the grid) |

Clicking a step while a factory pattern is selected copies it into Custom first, so you edit from where you are.

## Downbeat mute

The window starts on beat 1 (or beats 1 and 3, or every beat) and lasts 1/32, 1/16 or 1/8. Bar position comes from the host's
bar start and time signature when it gives them (Beats 1 & 3 then means beat 1 and the middle of the bar). Hits that start inside
the window are skipped, and the output (main and send) is ducked with a 1.2 ms ramp, so a long gate or a sustained chord is
cut for the window too. With Bubble off the mute still works as a rhythmic duck on the held chord.

## Output stages

- Drive: tanh with a small bias for even harmonics, normalised so the level stays put as drive goes up.
- Tone: 12 dB/oct low-pass, 1.2 kHz to 16 kHz.
- Chorus: two modulated taps (0.55 Hz and 0.83 Hz, 6 ms +- 2.8 ms), one per side, so the main output gets wide; the send stays mono.
- Spring send: the organ sum before drive, mono, 12 dB/oct high-pass (Low Cut, 40 to 800 Hz) and low-pass (High Cut, 1.5 to 12 kHz).
  Springs boom on low end and splash on top, so the default band is 220 Hz to 4.5 kHz. "Accents only" sends just the hard steps.

## Threads

The audio thread reads the parameter atomics once per block and passes a copy to the engine. The editor reads a few atomics from the
engine (step under the playhead, hit counter, mute state, voices, held notes) on a 30 Hz timer. Pattern editing and presets set host
parameters from the message thread, so automation and undo see them. The MIDI export reads the last chord the audio thread stored in atomics.

## UI

1080 x 680, scalable 60% to 200% with a fixed aspect ratio. Drawbars drag down to pull out (wheel and double-click work too);
caps follow the console colours (brown sub-bars, white octaves, black fifths and third). The step grid shows hard and soft steps,
the playhead, a flash on each hit and the mute window hatched. Four themes change the textures and knob styles: Roots (felt,
bakelite skirts), Dub Plate (vinyl grooves, chrome domes), Cabinet (wood grain, chicken-heads) and Tape Room (tape stripes, flat rings).

## Presets

16 factory presets (registration + the parameters that differ from the defaults): Roots Bubble, Offbeat Chop, Rocksteady Skank,
Double Pulse, Steppers Pump, One Drop Hush, Swing Bubble, Hollow Flute, Full Stops, Late Night Lead, Spring Feeder, Percussive Chop,
Dub Tremble, Rockers Shuffle (writes its own Custom steps), Gospel Pad and Grit Bubble. Loading a factory preset keeps your Custom
steps and Free BPM unless the preset sets them. User presets are XML `.bopreset` files.

## Tests

`tests/EngineTests.cpp` (ctest, about 1,040 checks):

- Parameter table: unique ids, defaults in range, choice counts match.
- Step clock: straight and swung step times, negative steps, half rate; mute windows for every mode and length, across bars.
- Drawbar pitch for all nine footages within 0.5 cent; 3 notches = -9 dB; drawbar 0 is silent.
- Offbeat at 120 bpm: 8 hits in 2 bars, every one within 1 ms of the grid; nothing before the first offbeat; the gate closes.
- Swing 66%: the odd step at 0.33 beats, the even one on the 8th.
- Downbeat mute: beat 1 silent in both bars, the "e" after it plays, beat 3 plays; sustained mode ducks beats 1 and 3.
- Free clock: the first hit lands on the key press, then keeps the 90 bpm offbeat.
- Same output at block sizes 64, 512 and 1000.
- Click adds a bright transient; percussion decays.
- Spring send: hard hits reach it, soft ones don't with Accents only, the main out still plays them, it is mono, low cut works.
- Sustain pedal latches the bubble and pedal-up stops it; switching Bubble off sustains the held chord.
- Every preset: registration valid, values in range, finite, makes sound, peak under 1.2 with a 4-note chord.
- CPU: 16 voices with all nine bars, click, percussion, drive and chorus; about 4% of one core in real time (limit 25%).

`tools/Snapshot.cpp` also checks both output buses, the free clock in the processor, step editing, the state round trip,
the MIDI export, every factory program, and that the built VST3 loads, makes sound and opens its editor.

## Open items

- No rotary speaker: the plan calls for a spring-ready output instead, and a rotary would fight the spring.
- Tonewheel leakage and the high-octave foldback of a real console are not modelled.
- The free clock assumes 4/4; with the host playing the host's time signature is used.
