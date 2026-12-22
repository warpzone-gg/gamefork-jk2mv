#!/usr/bin/env bash
# Joins the arm64 and x86_64 packages of scripts/build-macos.sh into one
# universal package, ad-hoc signed (not notarized):
#   dist/<version>/jedi-outcast-<version>-macos-universal.tar.gz
#
#   scripts/merge-macos.sh <version> <arm64.tar.gz> <x86_64.tar.gz>
set -euo pipefail
# no AppleDouble (._*) files in the archive (extended attributes stay: codesign keeps
# the signatures of the bundle's non-code files in them)
export COPYFILE_DISABLE=1
root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"
version="$1" arm="$(cd "$(dirname "$2")" && pwd)/$(basename "$2")" x86="$(cd "$(dirname "$3")" && pwd)/$(basename "$3")"
w=build/merge-macos
rm -rf "$w"; mkdir -p "$w/arm64" "$w/x86_64"
tar -C "$w/arm64" -xzf "$arm"
tar -C "$w/x86_64" -xzf "$x86"
out="$w/arm64/jedi-outcast"
xdir="$w/x86_64/jedi-outcast"
# files only one package has (the modules are named per architecture, e.g.
# jk2mvmenu_arm64.dylib / jk2mvmenu_x86_64.dylib) are taken as they are; every
# Mach-O file both have becomes universal (lipo refuses two of the same architecture)
(cd "$xdir" && find . -type f) | while read -r rel; do
	rel="${rel#./}"
	if [ ! -e "$out/$rel" ]; then
		mkdir -p "$(dirname "$out/$rel")"
		cp -p "$xdir/$rel" "$out/$rel"
	elif file "$out/$rel" | grep -q 'Mach-O'; then
		lipo -create "$out/$rel" "$xdir/$rel" -output "$out/$rel.universal"
		mv "$out/$rel.universal" "$out/$rel"
	fi
done
app="$out/jk2mvmp.app"
codesign --force --deep --sign - "$app"
codesign --verify --deep "$app"
lipo -info "$app/Contents/MacOS/jk2mvmp"
mkdir -p "dist/$version"
tarball="dist/$version/jedi-outcast-$version-macos-universal.tar.gz"
tar --no-mac-metadata -C "$w/arm64" -czf "$tarball" jedi-outcast
! tar tzf "$tarball" | grep -q "/\._" || { echo "AppleDouble files in $tarball" >&2; exit 1; }
echo "built $tarball"
