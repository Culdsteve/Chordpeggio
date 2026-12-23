#!/usr/bin/env bash
# Builds the web version of Chordpeggio.
#   Web/build.sh            WebAssembly build into docs/app (needs Emscripten's emcc on PATH)
#   Web/build.sh native     native test build (g++), runs a quick self-check
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
MODE="${1:-wasm}"
GEN="${GEN_DIR:-$ROOT/build-web/gen}"
mkdir -p "$GEN"

# The plug-in's code, unchanged: FactoryPresets (presets, dice, styles) and the processor functions
python3 "$ROOT/Web/extract.py" "$ROOT/Source/Plugin/PluginProcessor.cpp" "$GEN/ProcessorShared.inc"
sed 's#"\.\./Engine/#"Engine/#' "$ROOT/Source/Plugin/FactoryPresets.cpp" > "$GEN/FactoryPresets.cpp"
cp "$ROOT/Source/Plugin/FactoryPresets.h" "$GEN/"
cp "$ROOT/Web/PluginProcessor.h" "$ROOT/Web/WebProcessor.cpp" "$ROOT/Web/WebApi.cpp" "$GEN/"

ENGINE="Theory Pattern Presets LinePresets Engine HybridSynth OfflineRender Mixer Variation SoundFont TrackFx"
SRCS="$GEN/FactoryPresets.cpp $GEN/WebProcessor.cpp $GEN/WebApi.cpp"
for e in $ENGINE; do SRCS="$SRCS $ROOT/Source/Engine/$e.cpp"; done
INC="-I$GEN -I$ROOT/Web/shim -I$ROOT/Source -I$ROOT/Source/Engine -I$ROOT/Source/ThirdParty"

if [ "$MODE" = native ]; then
    OUT="$ROOT/build-web/native"
    mkdir -p "$OUT"
    g++ -std=c++17 -O2 $INC $SRCS -o "$OUT/chordpeggio_web_test" -lpthread
    (cd "$OUT" && ./chordpeggio_web_test "${2:-Monster - Troll Toll Bridge}")
    exit 0
fi

OUT="${OUT_DIR:-$ROOT/docs/app}"
mkdir -p "$OUT"
EXPORTS='["_malloc","_free"]'
# One file (JS + WebAssembly inlined) so the AudioWorklet and the export Worker can load it
# without fetch(); no file system, no threads (GitHub Pages can't send the headers threads need).
em++ -std=c++17 -O3 -flto -msimd128 $INC $SRCS \
    -sMODULARIZE=1 -sEXPORT_NAME=ChordpeggioModule -sENVIRONMENT=web,worker,shell \
    -sSINGLE_FILE=1 -sWASM_ASYNC_COMPILATION=0 -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=64MB -sMAXIMUM_MEMORY=1GB \
    -sFILESYSTEM=0 -sTEXTDECODER=1 -sDYNAMIC_EXECUTION=0 -sEXPORTED_RUNTIME_METHODS='["UTF8ToString","stringToUTF8","lengthBytesUTF8","HEAPU8","HEAPF32"]' \
    -sEXPORTED_FUNCTIONS="$EXPORTS" -sSTACK_SIZE=1MB \
    -o "$GEN/chordpeggio.js"
# engine.js = the engine + the AudioWorklet processor / export Worker code; then the page itself
cat "$GEN/chordpeggio.js" "$ROOT/Web/app/engine-tail.js" > "$OUT/engine.js"
cp "$ROOT/Web/app/index.html" "$ROOT/Web/app/app.js" "$ROOT/Web/app/app.css" "$OUT/"
ls -l "$OUT"
