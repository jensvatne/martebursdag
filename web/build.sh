#!/bin/sh
#claude: web port
# Builds the browser version and copies it into the website repo.
# Usage: web/build.sh [site folder]   (default: ../marteerkul-site/spill, next to this repo)
# Needs Emscripten (brew install emscripten).
set -e
cd "$(dirname "$0")/.."
site="${1:-../marteerkul-site/spill}"

emcmake cmake -S . -B build-web -G Ninja -DCMAKE_BUILD_TYPE=Release
rm -f build-web/index.html #claude: force a relink, so changed data/maps/sprites are always packed into index.data
cmake --build build-web

mkdir -p "$site"
cp build-web/index.html build-web/index.js build-web/index.wasm build-web/index.data "$site/"
#claude: music (not packed into index.data: the browser fetches each song when it is played)
mkdir -p "$site/music"
cp assets/audio/music/*.mp3 "$site/music/"
#claude: music done
echo "Copied the game to $site"
#claude: web port done
