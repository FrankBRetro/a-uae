#!/bin/sh
# Gets the sources of WinUAE (the version for Unix and the Mac) and of zlib, as they were when this was made, and puts our changes in.
set -e
cd "$(dirname "$0")"
UAE=4ff266ebfa56e5ff868137e73f4fd3f3dde4fc3f
if [ ! -d winuae ]; then
    mkdir winuae
    cd winuae
    git init -q
    git remote add origin https://github.com/reinauer/WinUAE.git
    git fetch -q --depth 1 origin $UAE
    git -c advice.detachedHead=false checkout -q FETCH_HEAD
    git apply ../patches/m68k.patch
    cd ..
fi
[ -d zlib ] || git clone -q --depth 1 --branch v1.3.1 https://github.com/madler/zlib.git zlib
echo "The sources are there. Now: make"
