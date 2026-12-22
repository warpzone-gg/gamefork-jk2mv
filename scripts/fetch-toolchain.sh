#!/usr/bin/env bash
# Downloads and builds what the release builds need, once, into .toolchain/.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
tc="$root/.toolchain"
mkdir -p "$tc/dl" "$tc/src"
OPENAL_VER=1.24.3
openal_linux() {
	[ -f "$tc/openal-linux/lib/libopenal.so.1" ] && return
	[ -f "$tc/dl/openal-soft-$OPENAL_VER.tar.gz" ] || curl -fsSLo "$tc/dl/openal-soft-$OPENAL_VER.tar.gz" "https://github.com/kcat/openal-soft/archive/refs/tags/$OPENAL_VER.tar.gz"
	[ -d "$tc/src/openal-soft-$OPENAL_VER" ] || tar -C "$tc/src" -xzf "$tc/dl/openal-soft-$OPENAL_VER.tar.gz"
	cmake -S "$tc/src/openal-soft-$OPENAL_VER" -B "$tc/build-openal" -G Ninja -DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_INSTALL_PREFIX="$tc/openal-linux" -DALSOFT_EXAMPLES=OFF -DALSOFT_UTILS=OFF -DALSOFT_TESTS=OFF >/dev/null
	ninja -C "$tc/build-openal" install >/dev/null
	rm -rf "$tc/build-openal"
}
case "${1:-all}" in
	openal-linux) openal_linux ;;
	all) openal_linux ;;
esac
