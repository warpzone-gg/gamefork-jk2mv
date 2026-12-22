#!/usr/bin/env bash
# Builds JK2 Warpzone for macOS on a Mac (Homebrew: cmake ninja sdl2) for this
# machine's architecture and packages it as
# dist/<version>/jedi-outcast-<version>-macos-<arch>.tar.gz
# (jedi-outcast/jk2mvmp.app plus licences). scripts/merge-macos.sh joins an
# arm64 and an x86_64 package into the universal one that is released.
#
#   scripts/build-macos.sh [version]      (default: VERSION)
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"
version="${1:-$(head -1 VERSION)}"
arch="$(uname -m)"
dist="dist/$version"
mkdir -p "$dist"
. scripts/libwarpzone.sh
fetch_libwarpzone universal-apple-darwin

b="build/macos-$arch"
cmake -S . -B "$b" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="$arch" \
	-DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 -DBuildMVDED=OFF \
	-DUseInternalJPEG=ON -DUseInternalPNG=ON -DUseInternalZLIB=ON -DUseInternalMiniZip=ON
ninja -C "$b" -j "${JOBS:-$(sysctl -n hw.ncpu)}"
ninja -C "$b" install >/dev/null

app="$b/out/Release/jk2mvmp.app"
[ -x "$app/Contents/MacOS/jk2mvmp" ] || { echo "no $app" >&2; exit 1; }
stage="build/stage-macos-$arch/jedi-outcast"
rm -rf "build/stage-macos-$arch"; mkdir -p "$stage/licenses"
cp -R "$app" "$stage/"
cp LICENSE "$stage/licenses/JK2MV-LICENSE.txt"
cp src/mvsdk/LICENSE.txt "$stage/licenses/MVSDK-LICENSE.txt"
cp packaging/licenses/NotoSansSC-OFL.txt "$stage/licenses/NotoSansSC-OFL.txt"
cp .toolchain/libwarpzone/universal-apple-darwin/THIRD-PARTY-NOTICES.html "$stage/licenses/libwarpzone-THIRD-PARTY-NOTICES.html"
cp .toolchain/libwarpzone/universal-apple-darwin/LICENSE-MIT "$stage/licenses/libwarpzone-LICENSE-MIT.txt"
cp packaging/README-player.txt "$stage/README.txt"
cp CHANGELOG.md "$stage/CHANGELOG.md"
tarball="$dist/jedi-outcast-$version-macos-$arch.tar.gz"
tar -C "build/stage-macos-$arch" -czf "$tarball" jedi-outcast
echo "built $tarball"
