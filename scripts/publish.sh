#!/usr/bin/env bash
# Publishes a built release to warpzone.gg as a hosted release, with the
# descriptor and the player-facing notes of that version from CHANGELOG.md.
#
#   scripts/publish.sh [version] [--prerelease]     (default: VERSION)
#
# Needs: WARPZONE_PUBLISH_TOKEN (this game's publish token, never print it),
# WZ = the wz CLI of the Warpzone platform (default: wz on PATH),
# WARPZONE_SERVER (default https://warpzone.gg). The assets are
# dist/<version>/jedi-outcast-<version>-*. A published version never changes:
# raise VERSION for every release.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"
version="$(head -1 VERSION)"
if [ $# -gt 0 ] && [ "${1#-}" = "$1" ]; then version="$1"; shift; fi
dist="dist/$version"
: "${WARPZONE_SERVER:=https://warpzone.gg}"
export WARPZONE_SERVER
[ -n "${WARPZONE_PUBLISH_TOKEN:-}" ] || { echo "WARPZONE_PUBLISH_TOKEN is not set" >&2; exit 1; }
wz="${WZ:-wz}"

assets=()
for f in "$dist"/jedi-outcast-"$version"-*; do
	[ -s "$f" ] && assets+=("$f")
done
[ ${#assets[@]} -gt 0 ] || { echo "nothing built in $dist" >&2; exit 1; }

notes="$dist/notes.md"
awk -v v="$version" '/^## /{p=($2==v); next} p' CHANGELOG.md > "$notes"
grep -q '[^[:space:]]' "$notes" || { echo "CHANGELOG.md has no section '## $version'" >&2; exit 1; }

# `plays` needs wz 0.3.83: an older wz refuses the key, so it is left out then
descriptor=packaging/warpzone/jedi-outcast.toml
wzv="$("$wz" --version | sed -n 's/^wz \([0-9.]*\).*/\1/p')"
if [ "$(printf '%s\n' 0.3.83 "$wzv" | sort -V | head -1)" != 0.3.83 ]; then
	echo "warning: wz $wzv is older than 0.3.83: publishing without plays" >&2
	descriptor="$dist/jedi-outcast.toml"
	grep -v '^plays = ' packaging/warpzone/jedi-outcast.toml > "$descriptor"
fi
"$wz" publish jedi-outcast "$version" "$@" --notes "$notes" \
	--descriptor "$descriptor" "${assets[@]}"
curl -fsS "$WARPZONE_SERVER/api/v1/games/jedi-outcast/releases/$version" >/dev/null
echo "published jedi-outcast $version"
