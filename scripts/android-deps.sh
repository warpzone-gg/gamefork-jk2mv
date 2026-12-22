#!/usr/bin/env bash
# Builds the native libraries the Android build needs, once, into
# .toolchain/android-arm64/ (SDL2, openal-soft, gl4es). scripts/build-android.sh calls it.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
tc="$root/.toolchain"
. "$root/scripts/android-env.sh"
out="$tc/android-arm64"
mkdir -p "$out/lib" "$out/include" "$tc/src" "$tc/dl"
cm() { cmake -G Ninja -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" \
	-DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-$ANDROID_MIN_API -DCMAKE_BUILD_TYPE=Release "$@"; }

SDL_VER=2.30.10
if [ ! -f "$out/lib/libSDL2.so" ]; then
	[ -f "$tc/dl/SDL2-$SDL_VER.tar.gz" ] || curl -fsSLo "$tc/dl/SDL2-$SDL_VER.tar.gz" "https://github.com/libsdl-org/SDL/releases/download/release-$SDL_VER/SDL2-$SDL_VER.tar.gz"
	[ -d "$tc/src/SDL2-$SDL_VER" ] || tar -C "$tc/src" -xzf "$tc/dl/SDL2-$SDL_VER.tar.gz"
	cm -S "$tc/src/SDL2-$SDL_VER" -B "$tc/build-sdl-android" -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST=OFF \
		-DCMAKE_INSTALL_PREFIX="$out" >/dev/null
	ninja -C "$tc/build-sdl-android" install >/dev/null
	rm -rf "$tc/build-sdl-android"
fi

OPENAL_VER=1.24.3
if [ ! -f "$out/lib/libopenal.so" ]; then
	[ -f "$tc/dl/openal-soft-$OPENAL_VER.tar.gz" ] || curl -fsSLo "$tc/dl/openal-soft-$OPENAL_VER.tar.gz" "https://github.com/kcat/openal-soft/archive/refs/tags/$OPENAL_VER.tar.gz"
	[ -d "$tc/src/openal-soft-$OPENAL_VER" ] || tar -C "$tc/src" -xzf "$tc/dl/openal-soft-$OPENAL_VER.tar.gz"
	cm -S "$tc/src/openal-soft-$OPENAL_VER" -B "$tc/build-openal-android" -DCMAKE_INSTALL_PREFIX="$out" \
		-DALSOFT_EXAMPLES=OFF -DALSOFT_UTILS=OFF -DALSOFT_TESTS=OFF -DALSOFT_REQUIRE_OPENSL=ON -DALSOFT_EMBED_HRTF_DATA=ON >/dev/null
	ninja -C "$tc/build-openal-android" install >/dev/null
	rm -rf "$tc/build-openal-android"
fi

if [ ! -f "$out/lib/libGL.a" ]; then
	[ -f "$tc/dl/gl4es.tar.gz" ] || curl -fsSLo "$tc/dl/gl4es.tar.gz" https://github.com/ptitSeb/gl4es/archive/refs/heads/master.tar.gz
	[ -d "$tc/src/gl4es-master" ] || tar -C "$tc/src" -xzf "$tc/dl/gl4es.tar.gz"
	cm -S "$tc/src/gl4es-master" -B "$tc/build-gl4es-android" -DANDROID=ON -DNOX11=ON -DSTATICLIB=ON \
		-DNOEGL=ON -DNO_INIT_CONSTRUCTOR=ON -DUSE_ANDROID_LOG=ON -DDEFAULT_ES=2 >/dev/null
	ninja -C "$tc/build-gl4es-android" >/dev/null
	cp "$(find "$tc/build-gl4es-android" "$tc/src/gl4es-master/lib" -name 'libGL*.a' 2>/dev/null | head -1)" "$out/lib/libGL.a"
	rm -rf "$out/include/gl4es"; mkdir -p "$out/include/gl4es"; cp -r "$tc/src/gl4es-master/include/." "$out/include/gl4es/"
	rm -rf "$tc/build-gl4es-android"
fi
ls -la "$out/lib"
