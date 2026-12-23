#!/usr/bin/env bash
# Builds the browser demo (Emscripten). Needs the Emscripten SDK (emsdk 3.1.50 or newer):
#   source /path/to/emsdk/emsdk_env.sh      (once per terminal)
#   ./build_web.sh                          (DEBUG=1 ./build_web.sh  -> unoptimized developer build)
# Result: build/web/mcpe.js, mcpe.wasm, mcpe.data (also copied to server/gamespace/demo/).
set -e
cd "$(dirname "$0")"
ROOT="$(cd ../.. && pwd)"
OUT="$ROOT/build/web"

command -v emcc >/dev/null 2>&1 || { echo "emcc not found. Install emsdk and run: source emsdk_env.sh"; exit 1; }
mkdir -p "$OUT/obj"

if [ -n "$DEBUG" ]; then OPT="-O0 -g1 -sASSERTIONS=1"; else OPT="-O2"; fi

# DEMO_MODE: demo version (no world saving, restricted menus)   NO_NETWORK: no multiplayer
# MCPE_WEB + WIN32: desktop keyboard/mouse behaviour.   No _DEBUG / GLDEBUG: no debug features.
CFLAGS="$OPT -std=gnu++98 -w -DMCPE_WEB -DWIN32 -DDEMO_MODE -DNO_NETWORK -DNDEBUG -D_CRT_SECURE_NO_WARNINGS -I$ROOT/src -sUSE_LIBPNG=1"

compile() {
	f="$1"
	o="$OUT/obj/$(echo "$f" | tr '/' '_').o"
	echo "  $f"
	emcc $CFLAGS -c "$ROOT/src/$f" -o "$o"
}
export -f compile
export CFLAGS ROOT OUT

echo "Compiling..."
grep -v '^#' sources.txt | grep -v '^[[:space:]]*$' | xargs -P "${JOBS:-$(nproc 2>/dev/null || echo 2)}" -I{} bash -c 'compile {}'

echo "Linking..."
cd "$OUT"
ls obj/*.o > objs.rsp
emcc @objs.rsp $OPT -o mcpe.js \
	-sUSE_LIBPNG=1 \
	-sLEGACY_GL_EMULATION=1 -sMIN_WEBGL_VERSION=1 -sMAX_WEBGL_VERSION=1 \
	-sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=134217728 -sSTACK_SIZE=5242880 \
	-sFORCE_FILESYSTEM=1 -sENVIRONMENT=web -sERROR_ON_UNDEFINED_SYMBOLS=0 \
	--preload-file "$ROOT/data@/data"

DEST="$ROOT/server/gamespace/demo"
if [ -d "$DEST" ]; then
	cp mcpe.js mcpe.wasm mcpe.data "$DEST/"
	echo "Copied to $DEST"
fi
echo "Done: $OUT/mcpe.js mcpe.wasm mcpe.data"
