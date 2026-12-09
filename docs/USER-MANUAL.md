# πMorpH — User manual

[Français](MODE-EMPLOI.md)

Pick a sound. Play a note. Let its timbre travel.

**πMorpH is a polyphonic wavetable synthesizer.** Each voice moves through an XY space, follows a path and an orbit, then goes through two filters. Envelopes and LFOs bring it to life.

This guide covers version **0.3.0, Force Gen1 / ARM32**: the six-page "façade" interface, **100 sounds + INIT**, arpeggiator and LATCH.

## 1. First journey

Load πMorpH on a Plugin track.

Open **PRESET** at the top and choose a sound. The families range from basses to pads, plucks, leads, textures and keys. **INIT**, at the end of the list, is a simple starting point.

Play the pads or run a sequence. To hear a pad evolve, hold a chord, or switch **LATCH** on (ARP / PLAY page) so it keeps playing by itself.

Start with **X / Y** on SPACE, then go to MOTION to set the timbre in motion.

Choose the six pages at the bottom of the screen: **SPACE, MOTION, FILTER / ENV, LFO, MOD, ARP / PLAY**. Touch a knob and turn the data wheel, or use the Q-Links. An orange ring around a knob shows its value, which is also printed below it.

Menus (LFO shape, source, destination, arp mode…) open a compact panel; **CLOSE** shuts it without changing the choice.

## 2. SPACE — Choose your ground

![SPACE on the Force](images/space-force.png)

**X / Y** set the origin in the wavetable. Between two positions the waveforms blend gradually. Turning X or Y while a note plays does not click: the sound glides to the new position within a few milliseconds.

**TRANSPOSE** shifts the register from −24 to +24 semitones. **LEVEL** sets the volume; **PAN**, the stereo position.

The three displays:

- **WAVETABLE**: ten waveforms taken from the table, from the first (WAVE 1, front) to the last (LAST, back). **The orange line** is the waveform playing, at the height of the current position.
- **PLAYED WAVE**: the playing waveform, large. It is redrawn when you let go of X or Y.
- **SPACE X / Y**: the cross is the X / Y origin; the orange dot and its short trail show where the sound is, path and orbit included.

### Custom Wavetable — Your own material

The table name is shown under the drawing. Press **IMPORT**, then pick a WAV on **DISKS** or **USER**.

**First tap**: validation, **VALID in green**, without changing the sound.

**Second tap** on the same file: **LOADING in green**, then the panel closes.

**ERROR :** appears in red on failure; the current table stays loaded.

| WAV encoding | Channels | Samples per waveform | Waveforms |
|---|---|---|---|
| PCM 16-bit | Mono or stereo | 512 / 1024 / 2048 | 1–256 with consistent cycle metadata |
| PCM 32-bit | Mono or stereo | 512 / 1024 / 2048 | 1–256 with consistent cycle metadata |
| Float 32-bit | Mono or stereo | 512 / 1024 / 2048 | 1–256 with consistent cycle metadata |

Cycle metadata is honoured: a 64 × 2048 table stays a 64-waveform table. Without metadata, 256-waveform exports are detected by length; other layouts must be unambiguous. Stereo is averaged to mono and the level is normalized in memory. The WAV sample rate does not change the pitch: 44.1 and 48 kHz are accepted.

Presets and projects store **the WAV's path**: keep the file where it is. The original file is never modified.

## 3. MOTION — Draw the journey

![MOTION on the Force](images/motion-force.png)

The movement starts with each new voice. Its duration follows the Force tempo.

The bottom row chooses the course:

- **FIXED**: no path; the orbit can still act.
- **ONE SHOT**: one pass, then holds on the last point.
- **LOOP**: back to the start on each cycle.
- **PING-PONG**: there and back.

**PATH** — **RATE** sets the length of one pass, **1/16 to 4 BARS**. **DEPTH** scales the path around X / Y; at zero the path no longer moves the sound. **OFFSET** shifts its starting point. **POINTS** sets their number, **2 to 12**.

**ORBIT** — an ellipse is added to the path: **RATE** (period), **WIDTH / HEIGHT** (size; both at zero remove it), **PHASE** (start).

**POINT** — tap a coloured number under the map to select a point, then set **POINT X / Y**. **ADD POINT / REMOVE** add or remove one.

The **PATH** map shows the numbered points (each keeps its colour), a ring on the selected point, the X / Y cross and the sound's orange dot with its trail. The strip at the bottom unrolls the path over time: **X** in orange, **Y** in blue.

## 4. FILTER / ENV — Open, carve, sculpt

![FILTER / ENV on the Force](images/filter-env-force.png)

The sound goes through **HP → LP**: high-pass, then low-pass.

**HP CUTOFF** removes lows; **LP CUTOFF** closes the highs. **HP RES / LP RES** emphasize the cutoff region. **DRIVE** pushes the filter input. **KEYTRACK** makes the cutoffs follow the note pitch. **HP ENV / LP ENV** apply the filter envelope; a negative value reverses it.

**BYPASS, MS MK1, MS MK2** choose the character. In BYPASS, filters and drive are skipped.

Two envelopes per voice, **ATTACK, DECAY, SUSTAIN, RELEASE**:

- on the left, in orange, the **AMP ENVELOPE** shapes the volume;
- on the right, in blue, the **FILTER ENVELOPE** moves the cutoffs according to HP ENV / LP ENV.

The small graphs can be edited by touch too: drag one of the four handles. For a pluck: short attack, low sustain, short decay. For a pad: long attack and release.

**RESPONSE** shows the combined high-pass → low-pass response from 20 Hz to 20 kHz, at rest: it does not show envelopes or modulation.

## 5. LFO — Add movement

![LFO on the Force](images/lfo-force.png)

Two LFOs, to be connected in MOD. **ON** switches one on. The menu picks the shape:

- **SINE, TRIANGLE, RAMP UP, RAMP DOWN, SQUARE** for regular movement;
- **SAMPLE & HOLD, RANDOM SMOOTH, RANDOM WALK, RANDOM LOOP** for chance, stepped or smooth;
- **FREE CURVE** for your own curve, **BOUNCE** for bounces.

**SYNC** locks the speed to the tempo (otherwise Hz). **NOTE** restarts the LFO on each new note; off, it runs freely. Both LFOs are shared by all voices.

**RATE, DEPTH, OFFSET, PHASE** set speed, amount, offset and start. Depending on the shape, extra controls join the same row: **WIDTH** (SQUARE), **STEP** (RANDOM WALK), **LENGTH / EVOLVE** (RANDOM LOOP), **GRAVITY / BOUNCE** (BOUNCE). In **FREE CURVE**, eight small knobs **1 to 8** draw the curve.

The drawing shows **4 cycles** for regular shapes, **8** for random ones (a preview: the actual randomness differs).

**An LFO switched on without a MOD line does not change the sound.**

## 6. MOD — Connect ideas

![MOD on the Force](images/mod-force.png)

Eight lines: **SOURCE → DESTINATION → amount**. A negative amount reverses the action; **OFF**, **NONE** or an amount of 0 neutralize the line.

Sources: **LFO 1/2, AMP ENV, FILTER ENV, VELOCITY, NOTE, MOD WHEEL, PRESSURE**.

Destinations: **POSITION X/Y, PATH RATE, ORBIT RATE/WIDTH/HEIGHT, PITCH, HP/LP CUTOFF, HP/LP RESONANCE, AMPLITUDE, PAN**.

Try **LFO 1 → POSITION Y → 6** for subtle movement, **VELOCITY → LP CUTOFF → 10** to open the sound as you play harder, **MOD WHEEL → POSITION X → 12** to explore the timbre with the wheel.

Lines aimed at the same destination add up.

## 7. ARP / PLAY — Arpeggiate and play

![ARP / PLAY on the Force](images/arp-play-force.png)

### ARP

The arpeggiator plays held notes as a tempo-locked pattern. Each arpeggiated note is a full πMorpH note.

- **MODE**: OFF or one of 20 modes (UP, DOWN, UP/DOWN, THUMB, PINKY, CONVERGE, DIVERGE, PLAYED, CHORD, RANDOM…).
- **RATE**: from one bar to 1/64, triplets and dotted included. When the transport runs, the pattern starts on the grid.
- **REPEATS**: INF or 1 to 16 cycles. **RETRIG**: OFF, every NOTE, or every 1/4, 1/2, BAR, 2 or 4 BARS.
- **OCTAVES** (1 to 4), **GATE**, **CHANCE**, **OFFSET** (start step, −8 to +8).

![Choosing the arp mode](images/arp-mode-force.png)

### PLAY

- **POLY / MONO / LEGATO**: chords; one voice with retriggered envelopes; one voice where tied notes keep envelopes and movement.
- **VOICES**: 1 to 8 voices (8 by default). Beyond that, the oldest note gives way. Lowering VOICES saves CPU only when many notes sound together (chords, arpeggios with a long release).
- **GLIDE**: pitch glide between notes, mostly in MONO or LEGATO. **BEND RANGE**: pitch-bend range.
- **LATCH** keeps notes after release, with or without the arpeggiator: perfect for drones. Notes pressed together are kept together; once everything is released, the next note or chord replaces the previous one. Turning LATCH off releases the held notes. The sustain pedal also holds the arpeggio.
- **PANIC** stops all notes.

## 8. Keep your discoveries

The **PRESET** menu holds **100 sounds + INIT**, built on the 100 included tables; Velvet Field comes first. The presets are starting points: dive in, they are meant to be reshaped.

Use the Force's native saving to keep a preset or your project: the selected table and settings are stored together.

**Since 0.2.0**: the DELAY / REVERB page has been removed to keep πMorpH light. 0.2.0 projects and presets reopen with the same synth sound, without those effects; use the Force's own effects instead. Recorded parameter automation must be redone: the parameter numbering has changed.

**To start simply: load INIT, play a note and explore X / Y.**
