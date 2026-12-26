#!/bin/sh
# Everything: the sources, UAE.TTP and AMIGA.PRG, and the folder DIST/A-UAE to copy to the Atari's drive
set -e
cd "$(dirname "$0")"
command -v m68k-atari-mint-g++ >/dev/null || { echo "m68k-atari-mint-g++ (the C++ compiler) is missing"; exit 1; }
sh get.sh
make -k -j"$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)" 2>&1 | tee build.log
[ -f UAE.TTP ] || { echo "UAE.TTP was not built: see build.log"; exit 1; }
for d in ../spasm ../../spasm "$HOME/work/vibe/spasm"; do
    [ -f "$d/Makefile" ] && SPASM="$(cd "$d" && pwd)" && break
done
make -C launcher SPASM="$SPASM"
mkdir -p DIST/A-UAE/KICK DIST/A-UAE/DISKS
cp UAE.TTP launcher/AMIGA.PRG configs/*.UAE COPYING README.TXT DIST/A-UAE/
echo "DIST/A-UAE is ready. Kickstart files go into KICK, disks into DISKS."
