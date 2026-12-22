#!/usr/bin/env bash
# Builds JK2 Warpzone for macOS on a Mac (Xcode command line tools and CMake) for
# this machine's architecture and packages it as
# dist/<version>/jedi-outcast-<version>-macos-<arch>.tar.gz
# (jedi-outcast/jk2mvmp.app plus licences). SDL2 is built from source once into
# .toolchain/sdl2-macos-<arch> (macOS 11 and newer). scripts/merge-macos.sh joins an
# arm64 and an x86_64 package into the universal one that is released.
#
#   scripts/build-macos.sh [version]      (default: VERSION)
set -euo pipefail
# no AppleDouble (._*) files in the archive (extended attributes stay: codesign keeps
# the signatures of the bundle's non-code files in them)
export COPYFILE_DISABLE=1
root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"
version="${1:-$(head -1 VERSION)}"
arch="$(uname -m)"
dist="dist/$version"
mkdir -p "$dist"
. scripts/libwarpzone.sh
fetch_libwarpzone universal-apple-darwin

jobs="${JOBS:-$(sysctl -n hw.ncpu)}"

SDL_VER=2.30.10
sdl="$root/.toolchain/sdl2-macos-$arch"
if [ ! -f "$sdl/lib/libSDL2-2.0.0.dylib" ]; then
	mkdir -p .toolchain/dl .toolchain/src
	[ -s ".toolchain/dl/SDL2-$SDL_VER.tar.gz" ] || curl -fsSL -o ".toolchain/dl/SDL2-$SDL_VER.tar.gz" \
		"https://github.com/libsdl-org/SDL/releases/download/release-$SDL_VER/SDL2-$SDL_VER.tar.gz"
	[ -d ".toolchain/src/SDL2-$SDL_VER" ] || tar -C .toolchain/src -xzf ".toolchain/dl/SDL2-$SDL_VER.tar.gz"
	cmake -S ".toolchain/src/SDL2-$SDL_VER" -B "build/sdl2-macos-$arch" -DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_OSX_ARCHITECTURES="$arch" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 -DCMAKE_INSTALL_PREFIX="$sdl" \
		-DCMAKE_INSTALL_NAME_DIR="$sdl/lib" -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST=OFF >/dev/null
	cmake --build "build/sdl2-macos-$arch" -j "$jobs" >/dev/null
	cmake --install "build/sdl2-macos-$arch" >/dev/null
	rm -rf "build/sdl2-macos-$arch"
fi

b="build/macos-$arch"
cmake -S . -B "$b" -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="$arch" \
	-DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 -DSystemProcessor="$arch" -DBuildMVDED=OFF \
	-DSDL2_INCLUDE_DIR="$sdl/include/SDL2" -DSDL2_LIBRARY="$sdl/lib/libSDL2-2.0.0.dylib" \
	-DUseInternalJPEG=ON -DUseInternalPNG=ON -DUseInternalZLIB=ON -DUseInternalMiniZip=ON
cmake --build "$b" -j "$jobs"
cmake --install "$b" >/dev/null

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
tar --no-mac-metadata -C "build/stage-macos-$arch" -czf "$tarball" jedi-outcast
echo "built $tarball"
