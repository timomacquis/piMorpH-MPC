# πMorpH 0.3.0 — Façade

Force Gen1 / ARM32 release, with an untested Gen2 ARM64 variant. **Same sound engine**: the 12 reference factory sounds render byte-identical to 0.2.0.

- **New interface on six pages**: SPACE, MOTION, FILTER / ENV, LFO, MOD, ARP / PLAY, with large knobs, values under each knob and graphs that follow the sound.
- **SPACE**: a 3D view of the wavetable (ten waveforms) with an orange line on the waveform being played, a large PLAYED WAVE display, and an X / Y map where an orange dot and its trail show where the sound is.
- **MOTION**: path map with numbered, colour-coded points and the sound's trail; an X / Y timeline of the path.
- **FILTER / ENV**: filter and both envelopes on one page; touch-editable envelope graphs with four handles; combined HP → LP response curve.
- **LFO**: both LFOs side by side, shape-specific controls (WIDTH, STEP, LENGTH / EVOLVE, GRAVITY / BOUNCE, the eight FREE CURVE points) on the same row; no more SHAPE sub-pages.
- **LATCH without the arpeggiator**, for drones: notes pressed together are held; the next note or chord replaces them; LATCH off releases them. **PANIC** button.
- **No more clicks when turning X / Y** or other timbre controls while notes play: position, path, orbit, filter, drive, level and pan glide over about 30 ms.
- **Lighter on the Force**: at most about 700 interface elements per page (some pages had over 2,000), live displays refreshed about 14 times per second, played waveform redrawn once X / Y are released.
- **DELAY / REVERB removed** to keep the instrument light; use the Force effects. 0.2.0 projects and presets reopen with the same synth sound, without those effects. Parameter numbering changed: recorded automation must be redone.
- Four factory sounds retouched on the Force: Velvet Field, Deep Bloom, Lunar Tide, Violet Cloud.
- Installation follows Akai's SDK rule: copy the plugin folder into `VST2 Plugins`.

PC validation: native engine, wrapper and notification-budget tests, arpeggiator, LATCH, display codes, 101 factory sounds, import, and an A/B render against 0.2.0. The build was installed and played on Force Gen1.

---

# πMorpH 0.2.0 — Arpeggiator and FX

Force Gen1 / ARM32 release, with an untested Gen2 ARM64 variant. **0.1.x projects and presets reopen with the same sound**: the new features start switched off.

- **ARP page**: native arpeggiator with 20 modes, tempo-locked RATE (bar to 1/64, triplets and dotted), REPEATS, RETRIG, LATCH (and sustain pedal), OCTAVES, GATE, CHANCE and OFFSET. Each arpeggiated note is a full πMorpH note.
- **FX page**: tape **DELAY** from *Dub Station* (SYNC/FREE, feedback to 120 %, DJ filter in the loop) followed by **REVERB** *Tidal Verb* (10 types including HALO+, ABYSS and CASCADE), in series. LEVEL 0 = off (default).
- **Live LFO dot**: a gold / violet dot follows each LFO along its curve on the LFO and SHAPE pages.
- **Colour charter**: amber when a selector leaves its neutral value (MOD SOURCE/DESTINATION, FILTER MODEL, ARP, RETRIG), blue outline for selectors without one; larger selector text; FILTER help text removed.
- 31 parameters appended (4,096 total, the host limit); existing indices are unchanged.
- **Installation follows Akai's SDK rule**: copy the plugin folder into `VST2 Plugins`. No installer script, no `Synths` folder, no MPC.settings entry. Remove an older catalogue installation with its own `uninstall.sh` first.

Third-party code (MIT): Dub Station (nachtaktiv303), CHOMPI TAPE 2.0, DaisySP, Tidal Verb (Fullban); see THIRD-PARTY.md. PC validation: sanitized engine, arpeggiator and effects tests, 101 factory sounds, skin references. The build was installed and used on Force Gen1.

---

# πMorpH 0.1.3 — Smoother display

Force Gen1 / ARM32 release, with an untested Gen2 ARM64 variant. **Sound, presets and projects are unchanged**: the synthesis code is identical to 0.1.2, and 0.1.2 projects reopen with the same sound.

- **SPACE**: lighter view. The 2,048-tile path drawing is removed. A gold cross shows X/Y and the path points appear as coloured, numbered dots; both follow the controls live. The blur and *Processing…* overlay are gone: the waveform stays visible and is redrawn after the gesture. The table name is left-aligned under the view.
- **MOTION**: same coloured, numbered points (one colour per point on both pages) and a ring on the selected point.
- **FILTER**: a single violet combined HP → LP response, which now follows the knobs smoothly (its values have their own small per-block budget). Title and legend now read **HIGH PASS > LOW PASS** / **HPF > LPF**: the device font has no arrow glyph.
- Lower CPU and memory: the engine no longer computes the hidden path tiles; graphics reads no longer take the lock shared with audio rendering; skin images reduced from 155 MB to 89 MB decoded.
- 36 passive display parameters appended (4,065 total); existing indices are unchanged.

PC validation: sanitized native engine and wrapper tests, notification budgets, skin references, and an A/B render showing byte-identical audio before and after the display changes. The candidate build was installed and used on Force Gen1.

---

# πMorpH 0.1.2 — Custom Wavetable

Import your own wavetables from the device drives. Force Gen1 / ARM32 release.

- IMPORT button in SPACE with a compact, dimmed-background disk browser and 36 px panel buttons.
- PCM16, PCM32 and float32 WAV; mono or stereo; up to 256 waveforms of 512, 1024 or 2048 samples each.
- Valid cycle metadata takes precedence, supporting 1–256 waveforms. The 64 × 2048 Vital-style table is accepted correctly. Metadata-free 256-frame exports retain their detection convention; incomplete or ambiguous tables are not trimmed or guessed.
- Browser first tap validates and caches the table: VALID in green. Second tap loads it: LOADING in green, then close. Errors use ERROR : in red.
- SPACE shows the current WAV filename and a 36 px IMPORT button with more space below the graph.
- Stereo is averaged to mono, decoded to the internal representation and peak-normalized in memory. The WAV sample-rate field does not alter oscillator pitch; no audio resampling is applied.
- Import preserves sound parameters and the source file. Saved presets/projects retain the absolute external path. Keep that file at the same location.
- Loading and browser scans run on the existing worker. A failed import retains the current table. A successful change retains the existing voice-reset behavior.
- Existing 4012 parameter indices are unchanged; 17 import/browser parameters are appended (4029 total).
- The native bank stays at 100 sounds + INIT. Existing regular-image padding and graphics notification limits are retained.

PC validation covers import formats, stereo cancellation, state persistence, failure fallback, browser navigation, latest-request wins, original factory sounds and native engine/wrapper sanitizer checks. The installed candidate was confirmed on Force Gen1; this release retains its identical engine, skin and factory bank.

---

# πMorpH 0.1.1

## Skin compatibility update

The 0.1.1 package was refreshed to pad all undersized regular images, including 50 static knob labels and 24 additional images used by LFO titles, on/off controls, cycle indicators and MOD row numbers. Their visible pixels, text positions, presets and engine binary are unchanged. This addresses undersized-image rendering compatibility; offline image and package checks pass, while confirmation on the Force is pending.

## New native preset bank

- 100 original multi-frame wavetable sound patches, plus INIT.
- Replaces the Adventure Kid bank assembled from individual single-cycle waveforms with dedicated multi-frame tables for scanning and morphing.
- Mono WAV, PCM 16-bit, 44.1 kHz; 1024 samples per waveform, 256 waveforms per table.
- Velvet Field is preset 1, with its edited settings recovered from the Force.
- The seven presets preceding Velvet Field in the private audition bank are omitted. Retained patches keep their names and sound settings.
- No synthesis or graphical-engine changes; Force Gen1 / ARMv7 only.

## Existing projects

This is a replacement factory bank, not a transparent migration. Projects referencing Adventure Kid table filenames require the previous 0.1.0 package and tables. Keep that package before updating.

## Validation

The previous 107-patch audition variant was installed on the author's Force. This exact 100-patch package is checked offline; installation and musical validation of this exact package remain pending. No new Verified status or CPU measurement is claimed.

---

# πMorpH 0.1.0

First public Force Gen1 / ARMv7 release.

- Eight-voice XY wavetable synthesis with a per-voice path and orbit.
- Independent amplitude/filter envelopes, MS-style HP/LP filters, eleven LFO shapes and eight modulation routes.
- Precise cached graphical previews, compact panels over a dimmed current screen, yellow opening selectors and 36 px panel choices.
- 294 Adventure Kid wavetable sounds plus INIT in the native PRESET menu.
- French and English manuals with native Force screenshots.

The waveforms are sourced from Adventure Kid's CC0 collection and its documented Animoog conversion. Credits and original notices are included. No private-bank or commercial instrument factory-table extractions are shipped.

PC engine/wrapper sanitizer checks, state roundtrips and all 295 factory renders pass. Earlier engine/skin versions were tried on the author's Force. Exact-release installation status is recorded separately in VALIDATION.md. No Verified catalog status, exhaustive device qualification, or Gen2 support is claimed.

Earlier private presets reference different tables. Keep their original private instrument and bank for those projects; this public bank is not a transparent replacement for those filenames.
