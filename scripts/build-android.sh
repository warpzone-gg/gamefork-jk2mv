#!/usr/bin/env bash
# Builds the Android APK of JK2 Warpzone (arm64-v8a) into dist/<version>/:
#   jedi-outcast-<version>-android.apk
#
#   scripts/build-android.sh        (version from VERSION; run after the Linux build,
#                                    which makes assetsmv2.pk3)
#
# No Gradle: aapt2, javac, d8, zipalign and apksigner from the SDK in .toolchain/android
# (JDK 17, build-tools 34, platform 34, NDK r27c). Native libraries: scripts/android-deps.sh.
# Signing key: $ANDROID_KEYSTORE with its password in $ANDROID_KEYSTORE_PASS_FILE (default
# .signing/android.keystore(.pass), git-ignored; made once if missing: keep it, updates need the same key).
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"
. scripts/android-env.sh
version="$(head -1 VERSION)"
IFS=. read -r vmaj vmin vpat <<<"$version"
vcode=$((vmaj * 10000 + vmin * 100 + vpat))
dist="dist/$version"
mkdir -p "$dist"
jobs="${JOBS:-$(nproc)}"

[ -f "$ANDROID_JAR" ] && [ -d "$NDK" ] || { echo "Android SDK (build-tools 34, platform 34) or NDK 27.2.12479018 missing (scripts/android-env.sh)" >&2; exit 1; }
scripts/android-deps.sh >/dev/null

# libwarpzone for Android
t=aarch64-linux-android
. scripts/libwarpzone.sh
fetch_libwarpzone "$t"

# the engine (libmain.so) and the game modules
cmake -S . -B build/android-release -G Ninja -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" \
	-DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-$ANDROID_MIN_API -DCMAKE_BUILD_TYPE=Release \
	-DBuildMVDED=OFF -DUseInternalJPEG=ON -DUseInternalPNG=ON -DUseInternalZLIB=ON -DUseInternalMiniZip=ON >/dev/null
ninja -C build/android-release -j "$jobs" >/dev/null
rel=build/android-release/out/Release
assets2=build/linux-release/out/Release/base/assetsmv2.pk3
[ -f "$assets2" ] || { echo "$assets2 missing: build Linux first (scripts/build-release.sh linux)" >&2; exit 1; }

stage=build/stage-android
rm -rf "$stage"; mkdir -p "$stage/apk/lib/arm64-v8a" "$stage/apk/assets/engine/base" "$stage/apk/assets/licenses" "$stage/classes" "$stage/res"
strip=$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip
lib="$stage/apk/lib/arm64-v8a"
cp "$rel/libmain.so" .toolchain/android-arm64/lib/libSDL2.so .toolchain/android-arm64/lib/libopenal.so "$lib/"
# the menu module is always native (game, cgame and ui run as QVMs, as on the desktop);
# it must be named lib*.so to be installed with the app (Sys_LoadModuleLibrary)
cp "$rel/jk2mvmenu_arm64.so" "$lib/libjk2mvmenu_arm64.so"
"$strip" --strip-unneeded "$lib"/*.so
cp "$rel/base/assetsmv.pk3" "$assets2" "$stage/apk/assets/engine/base/"
cp LICENSE "$stage/apk/assets/licenses/JK2MV-LICENSE.txt"
cp src/mvsdk/LICENSE.txt "$stage/apk/assets/licenses/MVSDK-LICENSE.txt"
cp packaging/licenses/NotoSansSC-OFL.txt "$stage/apk/assets/licenses/"
cp ".toolchain/libwarpzone/$t/THIRD-PARTY-NOTICES.html" "$stage/apk/assets/licenses/libwarpzone-THIRD-PARTY-NOTICES.html"
cp ".toolchain/libwarpzone/$t/LICENSE-MIT" "$stage/apk/assets/licenses/libwarpzone-LICENSE-MIT.txt"
cp .toolchain/src/gl4es-master/LICENSE "$stage/apk/assets/licenses/gl4es-LICENSE.txt"
cp .toolchain/src/SDL2-2.30.10/LICENSE.txt "$stage/apk/assets/licenses/SDL2-LICENSE.txt"
cp .toolchain/src/openal-soft-1.24.3/COPYING "$stage/apk/assets/licenses/openal-soft-COPYING.txt"
cp CHANGELOG.md "$stage/apk/assets/"

# resources and manifest
sed -e "s/@VERSION_CODE@/$vcode/" -e "s/@VERSION@/$version/" android/AndroidManifest.xml > "$stage/AndroidManifest.xml"
"$BUILD_TOOLS/aapt2" compile --dir android/res -o "$stage/res.zip"
"$BUILD_TOOLS/aapt2" link -o "$stage/base.apk" -I "$ANDROID_JAR" --manifest "$stage/AndroidManifest.xml" \
	--java "$stage/gen" "$stage/res.zip" -A "$stage/apk/assets"

# Java: SDL's activity and ours
sdljava=.toolchain/src/SDL2-2.30.10/android-project/app/src/main/java
find "$sdljava" android/src "$stage/gen" -name '*.java' > "$stage/sources.txt"
javac -nowarn -source 8 -target 8 -encoding UTF-8 -classpath "$ANDROID_JAR" -d "$stage/classes" @"$stage/sources.txt" 2>&1 | grep -v "^warning: \[options\]\|^Note:\|^[0-9] warning" || true
find "$stage/classes" -name '*.class' > "$stage/classes.txt"
"$BUILD_TOOLS/d8" --release --min-api "$ANDROID_MIN_API" --lib "$ANDROID_JAR" --output "$stage" @"$stage/classes.txt"

# put it together: dex and native libraries into the APK, align, sign
python3 - "$stage" <<'EOF'
import os, sys, zipfile
stage = sys.argv[1]
with zipfile.ZipFile(f"{stage}/base.apk", "a") as z:
    z.write(f"{stage}/classes.dex", "classes.dex", zipfile.ZIP_DEFLATED)
    for name in sorted(os.listdir(f"{stage}/apk/lib/arm64-v8a")):
        z.write(f"{stage}/apk/lib/arm64-v8a/{name}", f"lib/arm64-v8a/{name}", zipfile.ZIP_DEFLATED)
EOF
"$BUILD_TOOLS/zipalign" -f -p 4 "$stage/base.apk" "$stage/aligned.apk"

ks="${ANDROID_KEYSTORE:-.signing/android.keystore}"
kspass="${ANDROID_KEYSTORE_PASS_FILE:-$ks.pass}"
if [ ! -f "$ks" ]; then
	mkdir -p "$(dirname "$ks")"
	head -c 24 /dev/urandom | base64 | tr -dc 'A-Za-z0-9' > "$kspass"
	keytool -genkeypair -keystore "$ks" -storepass "$(cat "$kspass")" -alias jk2wz \
		-keyalg RSA -keysize 3072 -validity 20000 -dname "CN=JK2 Warpzone" >/dev/null 2>&1
fi
apk="$dist/jedi-outcast-$version-android.apk"
"$BUILD_TOOLS/apksigner" sign --ks "$ks" --ks-pass "file:$kspass" --ks-key-alias jk2wz \
	--out "$apk" "$stage/aligned.apk"
rm -f "$apk.idsig"
echo "built $apk ($(du -h "$apk" | cut -f1))"
