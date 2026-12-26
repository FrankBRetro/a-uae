#!/bin/sh
# Everything: the sources, UAE.TTP and AMIGA.PRG, the folder DIST/A-UAE to copy to the Atari's drive, and that onto SpriNTtoMac's drive
#
#   sh build.sh                 builds and installs
#   sh build.sh --no-install    only builds
#   DRIVE=/folder sh build.sh   installs on another drive C (it gets APPS/A-UAE)
#
# Installing replaces the programs and the texts. Your configurations (*.UAE), Kickstarts, disks and hard disks are left alone.
set -e
cd "$(dirname "$0")"
install=1
case "${1:-}" in
    "") ;;
    --no-install) install=0 ;;
    *) echo "build.sh: unknown option $1"; exit 2 ;;
esac
command -v m68k-atari-mint-g++ >/dev/null || { echo "m68k-atari-mint-g++ (the C++ compiler) is missing"; exit 1; }
sh get.sh
make -k -j"$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)" 2>&1 | tee build.log
# an older UAE.TTP may still be there after an error: make knows whether this one is up to date
make -q >/dev/null 2>&1 || { echo "UAE.TTP was not built, and nothing is installed: see build.log"; exit 1; }
for d in ../spasm ../../spasm "$HOME/work/vibe/spasm"; do
    [ -f "$d/Makefile" ] && SPASM="$(cd "$d" && pwd)" && break
done
make -C launcher SPASM="$SPASM"
mkdir -p DIST/A-UAE/KICK DIST/A-UAE/DISKS
cp UAE.TTP launcher/AMIGA.PRG configs/*.UAE COPYING README.TXT DIST/A-UAE/
echo "DIST/A-UAE is ready. Kickstart files go into KICK, disks into DISKS."

[ $install = 1 ] || exit 0
DRIVE=${DRIVE:-../SpriNTtoMac/drive}
if [ ! -d "$DRIVE" ]; then
    echo "Not installed: there is no folder $DRIVE"
    exit 0
fi
to=$DRIVE/APPS/A-UAE
mkdir -p "$to/KICK" "$to/DISKS"
for f in UAE.TTP AMIGA.PRG COPYING README.TXT; do
    # under another name first, so that there is never half a program
    cp "DIST/A-UAE/$f" "$to/NEW.TMP"
    mv -f "$to/NEW.TMP" "$to/$f"
done
for f in DIST/A-UAE/*.UAE; do
    [ -e "$to/$(basename "$f")" ] || cp "$f" "$to/"
done
echo "Installed in $(cd "$to" && pwd). Close AMIGA.PRG and start it again."
