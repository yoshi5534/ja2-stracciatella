#!/usr/bin/env bash
# Checks a package of the game (.zip, .apk, .AppImage) or a folder: the mod
# unfinished-business is in it, and no original data of Unfinished Business.
#
# Fails if mods/unfinished-business/manifest.json is missing, if a file under
# mods/unfinished-business/ ends in something else than .json or .lua, or if
# any file is original data: a .bik or .smk video, intro.mpg or
# missileending.mpg (the videos of Unfinished Business, also converted),
# anything in a folder Data-UB, or a .slf other than editor.slf (built by
# release builds) and empty.slf (test data). Names are compared without case.
# Runs with bash 3.2 (macOS).
#
# Exit code: 0 = in order, 1 = failed, 2 = wrong call

set -u -o pipefail

if [ $# -ne 1 ]; then
	echo "Usage: $0 <package.zip|package.apk|package.AppImage|folder>" >&2
	exit 2
fi
package=$1
lower_package=$(printf '%s' "$package" | tr '[:upper:]' '[:lower:]')

# One path per line, relative to the root of the package
list_files() {
	case $lower_package in
		*.zip|*.apk)
			unzip -Z1 -- "$package" | grep -v '/$'
			;;
		*.appimage)
			local tmp status appimage
			appimage=$(cd -- "$(dirname -- "$package")" && pwd)/$(basename -- "$package") &&
				tmp=$(mktemp -d) || return 1
			(cd -- "$tmp" && "$appimage" --appimage-extract > /dev/null) &&
				(cd -- "$tmp/squashfs-root" && find . \( -type f -o -type l \) | sed 's|^\./||')
			status=$?
			rm -rf -- "$tmp"
			return $status
			;;
	esac
}

if [ -d "$package" ]; then
	files=$(cd -- "$package" && find . \( -type f -o -type l \) | sed 's|^\./||') || exit 1
elif [ -f "$package" ]; then
	case $lower_package in
		*.zip|*.apk|*.appimage) ;;
		*)
			echo "Not a .zip, .apk, .AppImage or folder: $package" >&2
			exit 2
			;;
	esac
	files=$(list_files) || { echo "Cannot read: $package" >&2; exit 1; }
else
	echo "No such package or folder: $package" >&2
	exit 2
fi

failed=
fail() {
	echo "$package: $1" >&2
	failed=1
}

if ! grep -qiE '(^|/)mods/unfinished-business/manifest\.json$' <<< "$files"; then
	fail "no mods/unfinished-business/manifest.json"
fi
while IFS= read -r file; do
	[ -n "$file" ] && fail "not a .json or .lua file in the mod: $file"
done < <(grep -iE '(^|/)mods/unfinished-business/' <<< "$files" | grep -viE '\.(json|lua)$')
while IFS= read -r file; do
	[ -n "$file" ] && fail "original game data: $file"
done < <({
	grep -iE '\.(bik|smk)$|(^|/)(intro|missileending)\.mpg$|(^|/)data-ub/' <<< "$files"
	grep -iE '\.slf$' <<< "$files" | grep -viE '(^|/)data-ub/' | grep -viE '(^|/)(editor|empty)\.slf$'
})

if [ -n "$failed" ]; then
	exit 1
fi
# BSD wc (macOS) pads the count with spaces
echo "$package: in order ($(wc -l <<< "$files" | tr -d ' ') files)"
