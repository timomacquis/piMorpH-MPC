# Third-party sources and licenses

πMorpH is distributed under GPL-3.0-or-later. Component licenses and notices remain applicable.

- MPC VST wrapper: MIT, locally customized for native programs, saved state, bounded notifications, Q-Link mapping and cached graphics. Source and inherited provenance under `third_party/mpc-wrapper`; no claim of byte identity with upstream.
- Titillium Web Regular: SIL OFL 1.1, font and license under `reference/fonts`.
- Open MPC release tools: MIT, pinned under `third_party/open-mpc-release`.

## Factory wavetables

The factory bank contains 100 original multi-frame wavetable files supplied for inclusion in the factory bank with redistribution permission. Format: mono WAV, PCM 16-bit, 44.1 kHz, 1024 samples per waveform, 256 waveforms per table. Original PCM is preserved; frame-size metadata is added for the loader. The bank includes 100 sound patches plus INIT. Velvet Field, Deep Bloom, Lunar Tide and Violet Cloud incorporate presets edited on the Force.

GCC 10 runtime libraries are linked statically under the GCC Runtime Library Exception. The runtime binary does not require a separate device libstdc++ installation.

