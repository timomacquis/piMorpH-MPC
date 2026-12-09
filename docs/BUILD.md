# Building πMorpH 0.3.0

Target: Force Gen1, ARMv7 hard-float. The x86_64 build is for offline tests.

Requirements: Python 3, Pillow, GCC/G++ C++17, Google Chrome or Chromium (to render the interface images), and an ARMv7 cross-toolchain. `scripts/prepare_toolchain.py` prepares the GCC 10 C++ sysroot under `build/gen1-sysroot`; set `PIMORPH_SYSROOT` to the root containing ARMv7 GCC/G++ 12 and its host libraries. No compiler/sysroot is shipped in the source archive.

```sh
python3 tools/prepare_tables.py
python3 scripts/prepare_toolchain.py
python3 scripts/generate.py          # parameters, display sizes (src/facade_dims.h), 101 programs
python3 scripts/build.py             # ARMv7 plugin + x86_64 test library
python3 scripts/facade_assets.py     # interface images into src/skin (needs Chrome)
python3 scripts/build_facade_skin.py # TUI.json + stroke atlases
python3 scripts/test_native.py
python3 tests/factory_sounds_test.py
python3 tests/import_test.py
python3 scripts/package_release.py
```

`scripts/candidat-0.3.0.sh` chains these steps from WSL and installs on the Force only with `DEPLOY=1`.

The 100 original multi-frame wavetables are included under `Wavetables`. `presets/factory-bank.json` is the authoritative bank order and complete sound-state definition. Generation preserves these states rather than rerandomizing them.

0.3.0 renumbers the parameters (1,632 in total): musical parameters first, then display-only parameters that are never saved. Saved states are text (`PMORPH1` key/value lines), so presets and projects from earlier versions still load; keys of removed features (`dub_*`, `tv_*`) are ignored.

The interface (`scripts/facade_geo.py`, `build_facade_skin.py`) follows the shared π design charter: integer sizes only in TUI.json, at most about 700 components per page, live displays published by the engine at about 14 Hz under a notification budget of 6 values per block. `scripts/preview_facade.py` renders PC previews of the pages.

Packaging uses the pinned Open MPC release tools and validates the portable catalog format. It does not access or install on a device.
