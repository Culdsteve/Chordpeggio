#!/usr/bin/env bash
# Builds the Windows x64 VST3 + Standalone from Linux (clang-cl + lld-link + xwin SDK)
# and packages release/Chordpeggio-Windows-x64.zip.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
XWIN_DIR="${XWIN_DIR:-$HOME/.xwin-sdk}"
BUILD="${BUILD:-$ROOT/build-win}"

if [ ! -d "$XWIN_DIR/crt" ]; then
    command -v xwin >/dev/null || cargo install xwin --locked
    xwin --accept-license --arch x86_64 splat --output "$XWIN_DIR"
fi

cmake -B "$BUILD" -S "$ROOT" -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/clang-cl-xwin.cmake" \
      -DXWIN_DIR="$XWIN_DIR" -DCMAKE_BUILD_TYPE=Release -DCHORDPEGGIO_BUILD_SELFTEST=OFF ${EXTRA_CMAKE_ARGS:-}

# The Windows SDK uses mixed-case file names; add case aliases on demand.
for _ in $(seq 1 15); do
    if cmake --build "$BUILD" --target Chordpeggio_VST3 Chordpeggio_Standalone ChordpeggioScanner -j"$(nproc)" > "$BUILD/build.log" 2>&1; then break; fi
    missing=$(grep -oE "fatal error: '[^']+' file not found|could not open '[^']+'" "$BUILD/build.log" | grep -oE "'[^']+'" | tr -d "'" | sort -u)
    [ -z "$missing" ] && { tail -40 "$BUILD/build.log"; exit 1; }
    for m in $missing; do
        base=$(basename "$m"); found=$(find "$XWIN_DIR" -iname "$base" -not -type l | head -1)
        [ -n "$found" ] && ln -sf "$(basename "$found")" "$(dirname "$found")/$base"
    done
done

STAGE="$BUILD/stage/Chordpeggio-Windows-x64"
rm -rf "$BUILD/stage" && mkdir -p "$STAGE/Audio Examples"
cp -r "$BUILD/Chordpeggio_artefacts/Release/VST3/Chordpeggio.vst3" "$STAGE/"
cp "$BUILD/Chordpeggio_artefacts/Release/Standalone/Chordpeggio.exe" "$STAGE/"
# out-of-process VST scanner helper: next to the standalone and inside the VST3 bundle
SCANNER="$BUILD/ChordpeggioScanner_artefacts/Release/ChordpeggioScanner.exe"
cp "$SCANNER" "$STAGE/"
cp "$SCANNER" "$STAGE/Chordpeggio.vst3/Contents/x86_64-win/"
cp "$ROOT/README.md" "$ROOT/docs/INSTALL.txt" "$STAGE/"
cp "$ROOT"/docs/audio/*.mp3 "$STAGE/Audio Examples/"
mkdir -p "$ROOT/release"
(cd "$BUILD/stage" && rm -f "$ROOT/release/Chordpeggio-Windows-x64.zip" && zip -qr "$ROOT/release/Chordpeggio-Windows-x64.zip" Chordpeggio-Windows-x64)
echo "Packaged $ROOT/release/Chordpeggio-Windows-x64.zip"
