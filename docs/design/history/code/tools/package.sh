#!/bin/sh
# Builds the web release and writes dist/web-3d-engine-web.zip, ready to upload to a static host.
set -eu
cd "$(dirname "$0")/.."
PATH="/opt/homebrew/bin:$HOME/.cargo/bin:$PATH"
emcmake cmake -S . -B build/web >/dev/null
cmake --build build/web -j8 >/dev/null
mkdir -p dist
cp build/web/index.html build/web/index.js build/web/index.wasm dist/
# Netlify and Cloudflare Pages read this file; other hosts need the same two headers set their own way.
printf '/*\n  Cross-Origin-Opener-Policy: same-origin\n  Cross-Origin-Embedder-Policy: require-corp\n' > dist/_headers
(cd dist && zip -q -9 -FS web-3d-engine-web.zip index.html index.js index.wasm _headers)
ls -l dist/web-3d-engine-web.zip
