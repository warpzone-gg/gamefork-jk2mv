#!/usr/bin/env bash
# Builds the release packages of JK2 Warpzone into dist/<version>/.
#
#   scripts/build-release.sh [linux|windows|android|all]     (version from VERSION)
#
# Toolchain bits live in .toolchain/ (git-ignored, downloaded once):
#   .toolchain/openal-linux     openal-soft built for Linux (scripts/fetch-toolchain.sh)
#   .toolchain/libwarpzone/<t>  libwarpzone, pinned in scripts/libwarpzone.sh
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"
what="${1:-all}"
version="$(head -1 VERSION)"
dist="dist/$version"
mkdir -p "$dist"
jobs="${JOBS:-$(nproc)}"
. scripts/libwarpzone.sh

copy_libwarpzone() {
	fetch_libwarpzone "$1"
	test -f ".toolchain/libwarpzone/$1/lib/libwarpzone.a" || { echo "libwarpzone for $1 missing" >&2; exit 1; }
}

common_files() {
	local out="$1"
	mkdir -p "$out/licenses"
	cp LICENSE "$out/licenses/JK2MV-LICENSE.txt"
	cp src/mvsdk/LICENSE.txt "$out/licenses/MVSDK-LICENSE.txt"
	cp packaging/licenses/NotoSansSC-OFL.txt "$out/licenses/NotoSansSC-OFL.txt"	# the Cyrillic/Chinese glyphs (fonts/wz_intl)
	cp packaging/README-player.txt "$out/README.txt"
	cp CHANGELOG.md "$out/CHANGELOG.md"
	cp ".toolchain/libwarpzone/$2/THIRD-PARTY-NOTICES.html" "$out/licenses/libwarpzone-THIRD-PARTY-NOTICES.html"
	cp ".toolchain/libwarpzone/$2/LICENSE-MIT" "$out/licenses/libwarpzone-LICENSE-MIT.txt"
}

build_linux() {
	copy_libwarpzone x86_64-linux-gnu
	test -f .toolchain/openal-linux/lib/libopenal.so.1 || scripts/fetch-toolchain.sh openal-linux
	cmake -S . -B build/linux-release -G Ninja -DCMAKE_BUILD_TYPE=Release \
		-DUseInternalJPEG=ON -DUseInternalPNG=ON -DUseInternalZLIB=ON -DUseInternalMiniZip=ON \
		-DOPENAL_INCLUDE_DIR="$root/.toolchain/openal-linux/include" \
		-DOPENAL_LIBRARY="$root/.toolchain/openal-linux/lib/libopenal.so" >/dev/null
	ninja -C build/linux-release -j "$jobs" >/dev/null
	local rel=build/linux-release/out/Release
	local stage="build/stage-linux/jedi-outcast"
	rm -rf build/stage-linux; mkdir -p "$stage/lib" "$stage/base"
	cp "$rel/jk2mvmp" "$rel/jk2mvded" "$rel"/*.so "$stage/"
	cp "$rel"/base/*.pk3 "$stage/base/"
	cp packaging/linux/jedi-outcast packaging/linux/jedi-outcast-server "$stage/"
	chmod 755 "$stage/jedi-outcast" "$stage/jedi-outcast-server"
	cp -L .toolchain/openal-linux/lib/libopenal.so.1 "$stage/lib/"
	mkdir -p "$stage/lib/fallback"; cp -L "$(ldconfig -p | grep -m1 "libSDL2-2.0.so.0 (libc6,x86-64)" | sed "s/.*=> //")" "$stage/lib/fallback/libSDL2-2.0.so.0"
	strip "$stage/jk2mvmp" "$stage/jk2mvded" "$stage"/*.so "$stage"/lib/*.so* 2>/dev/null || true
	common_files "$stage" x86_64-linux-gnu
	local tarball="$dist/jedi-outcast-$version-linux-x86_64.tar.gz"
	tar -C build/stage-linux -czf "$tarball" jedi-outcast
	echo "built $tarball"
}

build_windows() {
	copy_libwarpzone x86_64-windows-gnu
	scripts/build-windows.sh "$version"
}

case "$what" in
	linux) build_linux ;;
	windows) build_windows ;;
	android) scripts/build-android.sh ;;
	all) build_linux; build_windows; scripts/build-android.sh ;;
	*) echo "usage: $0 [linux|windows|android|all]" >&2; exit 2 ;;
esac
(cd "$dist" && sha256sum jedi-outcast-* > SHA256SUMS)
cat "$dist/SHA256SUMS"
