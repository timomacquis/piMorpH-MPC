#!/usr/bin/env bash
# πMorpH 0.3.0 « façade » — construit, teste et assemble le dossier SDK Akai (WSL). S'arrête au premier échec.
# Ne publie rien, ne crée aucun commit. N'installe sur la Force QUE si DEPLOY=1 (accord de Greg).
#   bash scripts/candidat-0.3.0.sh                 → construction + tests + paquet, sans installation
#   DEPLOY=1 bash scripts/candidat-0.3.0.sh        → … puis installation dans « VST2 Plugins » (sauvegarde, relance MPC)
#   SKIP_BUILD=1 DEPLOY=1 bash scripts/candidat-0.3.0.sh → installation du paquet déjà construit
set -euo pipefail
FORCE_IP="${FORCE_IP:-10.104.227.70}"
S="/mnt/c/Users/Greg/Desktop/Force-VST-Porting/πMorpH/Candidates/0.3.0-candidate.1"
W=~/forcework/piMorpH-0.3.0c1
export PIMORPH_SYSROOT="/mnt/c/Users/Greg/Desktop/Force-VST-Porting/πClideaN/toolchain/root"
step(){ echo; echo "=== $* ==="; }
if [ "${SKIP_BUILD:-0}" = 1 ]; then cd "$W"; echo "SKIP_BUILD=1 : paquet déjà construit dans $W"; else
step "1/7 copie de travail ($W)"
mkdir -p ~/forcework && rm -rf "$W" && cp -a "$S" "$W" && cd "$W"
mkdir -p build && rm -rf build/skin build/Wavetables build/_avant-* && rm -rf _retire-0.3.0
[ -d build/gen1-sysroot ] || cp -a "$S/../0.1.2-perf-candidate.4/build/gen1-sysroot" build/
ln -s ../Wavetables build/Wavetables
step "2/7 paramètres, compilation x86_64 + ARMv7"; python3 scripts/build.py
step "3/7 interface façade (images de src/skin + planches de traits)"; python3 scripts/build_facade_skin.py
step "4/7 tests moteur, hôte, ARP, LATCH, effets, façade (1 à 3 min)"; python3 scripts/test_native.py
step "5/7 101 sons d'usine (plusieurs minutes) + import"; python3 tests/factory_sounds_test.py; python3 tests/import_test.py
step "6/7 paquet"; python3 scripts/package_release.py
sha256sum build/pimorph.so
fi
step "7/7 dossier au format SDK Akai"
python3 "$S/../../../Outils/sdk_from_catalog_zip.py" dist/piMorpH-0.3.0-mpc-armv7.zip build/vst2 --zip dist/piMorpH-0.3.0-vst2-armv7.zip
ls -la dist/piMorpH-0.3.0-*
[ "${DEPLOY:-0}" = 1 ] || { echo; echo "Paquet prêt (dist/). Pas d'installation : relancer avec DEPLOY=1 (et SKIP_BUILD=1) pour installer sur la Force."; exit 0; }
step "Installation dans VST2 Plugins (sauvegarde, staging, vérification, relance MPC)"
# Règle du 17/11/2026 : écriture uniquement dans « VST2 Plugins », jamais Synths ni MPC.settings.
FORCE_IP="$FORCE_IP" bash "$S/../../../Outils/deploy_vst2.sh" "$PWD/build/vst2/Timo - VST - πMorpH"
