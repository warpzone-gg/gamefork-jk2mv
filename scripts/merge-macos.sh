#!/usr/bin/env bash
# Joins the arm64 and x86_64 packages of scripts/build-macos.sh into one
# universal package, ad-hoc signed (not notarized):
#   dist/<version>/jedi-outcast-<version>-macos-universal.tar.gz
#
#   scripts/merge-macos.sh <version> <arm64.tar.gz> <x86_64.tar.gz>
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"
version="$1" arm="$(cd "$(dirname "$2")" && pwd)/$(basename "$2")" x86="$(cd "$(dirname "$3")" && pwd)/$(basename "$3")"
w=build/merge-macos
rm -rf "$w"; mkdir -p "$w/arm64" "$w/x86_64"
tar -C "$w/arm64" -xzf "$arm"
tar -C "$w/x86_64" -xzf "$x86"
out="$w/arm64/jedi-outcast"
# every Mach-O file of the arm64 bundle gets its x86_64 twin
find "$out" -type f | while read -r f; do
	rel="${f#$out/}"
	if file "$f" | grep -q 'Mach-O'; then
		other="$w/x86_64/jedi-outcast/$rel"
		[ -f "$other" ] || { echo "missing in the x86_64 package: $rel" >&2; exit 1; }
		lipo -create "$f" "$other" -output "$f.universal"
		mv "$f.universal" "$f"
	fi
done
app="$out/jk2mvmp.app"
codesign --force --deep --sign - "$app"
codesign --verify --deep "$app"
lipo -info "$app/Contents/MacOS/jk2mvmp"
mkdir -p "dist/$version"
tarball="dist/$version/jedi-outcast-$version-macos-universal.tar.gz"
tar -C "$w/arm64" -czf "$tarball" jedi-outcast
echo "built $tarball"
