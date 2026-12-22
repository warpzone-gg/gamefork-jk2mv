# libwarpzone (online play through Warpzone rooms), sourced by the build scripts.
# Pinned to a release of the Warpzone platform (github.com/warpzone-gg/warpzone);
# fetch_libwarpzone <triple> unpacks it once into .toolchain/libwarpzone/<triple>.
LIBWARPZONE_REPO=warpzone-gg/warpzone
LIBWARPZONE_VERSION=0.3.80

fetch_libwarpzone() {
	local t="$1" root dir ext pkg
	root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
	dir="$root/.toolchain/libwarpzone/$t"
	pkg="libwarpzone-$LIBWARPZONE_VERSION-$t"
	if [ -f "$dir/lib/libwarpzone.a" ] && [ "$(cat "$dir/PACKAGE" 2>/dev/null)" = "$pkg" ]; then
		return
	fi
	case "$t" in *windows*) ext=zip ;; *) ext=tar.gz ;; esac
	mkdir -p "$root/.toolchain/dl"
	local file="$root/.toolchain/dl/$pkg.$ext"
	[ -s "$file" ] || curl -fsSL -o "$file" "https://github.com/$LIBWARPZONE_REPO/releases/download/v$LIBWARPZONE_VERSION/$pkg.$ext"
	rm -rf "$dir" "$root/.toolchain/libwarpzone/$pkg"
	mkdir -p "$root/.toolchain/libwarpzone"
	if [ "$ext" = zip ]; then
		python3 -c 'import sys, zipfile; zipfile.ZipFile(sys.argv[1]).extractall(sys.argv[2])' "$file" "$root/.toolchain/libwarpzone"
	else
		tar -C "$root/.toolchain/libwarpzone" -xzf "$file"
	fi
	mv "$root/.toolchain/libwarpzone/$pkg" "$dir"
	echo "$pkg" > "$dir/PACKAGE"
}
