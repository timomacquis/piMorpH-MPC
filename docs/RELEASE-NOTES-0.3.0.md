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
