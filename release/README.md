# Download

The Windows download is built with Visual Studio by GitHub Actions on every push and
published on the `windows-build` release:

**https://github.com/Culdsteve/Chordpeggio/releases/download/windows-build/Chordpeggio-Windows-x64.zip**

(The old cross-compiled zip that used to sit in this folder was removed: Windows Defender's
machine-learning scan kept flagging it as a false positive.)

`scripts/build-windows-cross.sh` still writes a local `release/Chordpeggio-Windows-x64.zip`
if you want to cross-build one yourself on Linux.
