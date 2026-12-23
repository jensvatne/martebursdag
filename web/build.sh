#!/bin/sh
#claude: web port
# Builds the browser version and copies it into the website repo.
# Usage: web/build.sh [site folder]   (default: ../marteerkul-site/spill, next to this repo)
# Needs Emscripten (brew install emscripten).
set -e
cd "$(dirname "$0")/.."
site="${1:-../marteerkul-site/spill}"

emcmake cmake -S . -B build-web -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-web

mkdir -p "$site"
cp build-web/index.html build-web/index.js build-web/index.wasm build-web/index.data "$site/"
echo "Copied the game to $site"
#claude: web port done
