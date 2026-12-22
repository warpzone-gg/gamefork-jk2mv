#!/usr/bin/env bash
# Cross-builds JK2 Warpzone for Windows x64 with MinGW-w64 and packages it as
# dist/<version>/jedi-outcast-<version>-windows-x64.zip. The QVMs
# (assetsmv2.pk3) come from the Linux build, which must have run first.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"
version="${1:-$(head -1 VERSION)}"
dist="dist/$version"
L="$root/libs"
test -f build/linux-release/out/Release/base/assetsmv2.pk3 || { echo "build Linux first (assetsmv2.pk3)" >&2; exit 1; }
cmake -S . -B build/windows -G Ninja -DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.cmake \
	-DUseInternalJPEG=ON -DUseInternalPNG=ON -DUseInternalZLIB=ON -DUseInternalMiniZip=ON \
	-DOPENAL_LIBRARY="$L/OpenAL/lib/x64/OpenAL32.lib" -DOPENAL_INCLUDE_DIR="$L/OpenAL/include" \
	-DSDL2_LIBRARY="$L/SDL2/lib/x64/SDL2.lib" -DSDL2_INCLUDE_DIR="$L/SDL2/include" >/dev/null
ninja -C build/windows -j "${JOBS:-$(nproc)}" >/dev/null
rel=build/windows/out/Release
stage=build/stage-windows/jedi-outcast
rm -rf build/stage-windows; mkdir -p "$stage/base" "$stage/licenses"
cp "$rel/jk2mvmp.exe" "$rel/jk2mvded.exe" "$rel"/*.dll "$stage/"
cp build/linux-release/out/Release/base/assetsmv.pk3 build/linux-release/out/Release/base/assetsmv2.pk3 "$stage/base/"
cp "$L/SDL2/bin/x64/SDL2.dll" "$L/OpenAL/bin/x64/OpenAL32.dll" "$stage/"
x86_64-w64-mingw32-strip "$stage"/*.exe "$stage"/jk2*.dll "$stage"/cgame_x64.dll "$stage"/ui_x64.dll 2>/dev/null || true
cp LICENSE "$stage/licenses/JK2MV-LICENSE.txt"
cp src/mvsdk/LICENSE.txt "$stage/licenses/MVSDK-LICENSE.txt"
cp packaging/licenses/NotoSansSC-OFL.txt "$stage/licenses/NotoSansSC-OFL.txt"	# the Cyrillic/Chinese glyphs (fonts/wz_intl)
cp .toolchain/libwarpzone/x86_64-windows-gnu/THIRD-PARTY-NOTICES.html "$stage/licenses/libwarpzone-THIRD-PARTY-NOTICES.html"
cp .toolchain/libwarpzone/x86_64-windows-gnu/LICENSE-MIT "$stage/licenses/libwarpzone-LICENSE-MIT.txt"
sed 's/$/\r/' packaging/README-player.txt > "$stage/README.txt"
cp CHANGELOG.md "$stage/CHANGELOG.md"
zip="$root/$dist/jedi-outcast-$version-windows-x64.zip"
rm -f "$zip"
(cd build/stage-windows && python3 -c "
import os, sys, zipfile
z = zipfile.ZipFile(sys.argv[1], 'w', zipfile.ZIP_DEFLATED)
for d, _, fs in os.walk('jedi-outcast'):
    for f in sorted(fs):
        z.write(os.path.join(d, f))
" "$zip")
echo "built $zip"
