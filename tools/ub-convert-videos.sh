#!/usr/bin/env bash
# Converts the two videos of Unfinished Business into MPEG-1 files the game plays.
#
# Reads INTRO.BIK and MISSILEENDING.BIK straight out of INTRO.SLF in the UB data
# directory and writes intro/intro.mpg and intro/missileending.mpg into the output
# directory (by default the UB data directory itself). Needs ffmpeg with the
# binkvideo decoder and python3. FFMPEG names another ffmpeg executable.
#
# Exit code: 0 = converted, 1 = error, 2 = bad arguments

set -u

usage() {
	echo "Usage: $0 <ub-data-dir> [--out DIR] [--force]" >&2
	echo "  --out DIR  write into DIR/intro instead of <ub-data-dir>/intro" >&2
	echo "  --force    overwrite videos converted before" >&2
	exit 2
}

die() {
	echo "Error: $*" >&2
	exit 1
}

ub_dir=
out_dir=
force=
while [ $# -gt 0 ]; do
	case $1 in
		--out) [ $# -ge 2 ] || usage; out_dir=$2; shift 2 ;;
		--force) force=1; shift ;;
		-h|--help) usage ;;
		-*) usage ;;
		*) [ -z "$ub_dir" ] || usage; ub_dir=$1; shift ;;
	esac
done
[ -n "$ub_dir" ] || usage
[ -n "$out_dir" ] || out_dir=$ub_dir

ffmpeg=${FFMPEG:-ffmpeg}
command -v "$ffmpeg" >/dev/null || die "ffmpeg not found ($ffmpeg). Please install ffmpeg."
"$ffmpeg" -hide_banner -decoders 2>/dev/null | grep -qw binkvideo \
	|| die "this ffmpeg ($ffmpeg) cannot read Bink videos (decoder binkvideo missing)."
command -v python3 >/dev/null || die "python3 not found."

[ -d "$ub_dir" ] || die "UB data directory not found: $ub_dir"

# The converted videos are game data and must not end up in the repository
abs_path() {
	python3 -I -c 'import os, sys; print(os.path.realpath(sys.argv[1]))' "$1"
}
repo=$(abs_path "$(dirname -- "$0")/..")
out_abs=$(abs_path "$out_dir")
case $out_abs/ in
	"$repo"/*) die "output directory $out_abs is inside the repository $repo. Choose another one with --out." ;;
esac

# Finds the entry $2 of directory $1 whatever its case, prints its name
find_nocase() {
	local f want
	want=$(printf '%s' "$2" | tr '[:upper:]' '[:lower:]')
	for f in "$1"/*; do
		[ -e "$f" ] || continue
		if [ "$(basename -- "$f" | tr '[:upper:]' '[:lower:]')" = "$want" ]; then
			basename -- "$f"
			return 0
		fi
	done
	return 1
}

slf_name=$(find_nocase "$ub_dir" intro.slf) || die "INTRO.SLF not found in $ub_dir"
slf=$(abs_path "$ub_dir/$slf_name")

# Lists the usable entries of the SLF library: name, offset, length (tab separated)
entries=$(python3 -I - "$slf" <<'EOF'
import os, struct, sys
path = sys.argv[1]
size = os.path.getsize(path)
with open(path, 'rb') as f:
	header = f.read(532)
	if len(header) != 532:
		sys.exit('file too short for an SLF library')
	count = struct.unpack('<i', header[512:516])[0]
	if count < 0 or 532 + 280 * count > size:
		sys.exit('bad number of entries: %d' % count)
	f.seek(size - 280 * count)
	for _ in range(count):
		entry = f.read(280)
		name = entry[:256].split(b'\0')[0].decode('ascii', 'replace')
		offset, length, state = struct.unpack('<IIB', entry[256:265])
		if state != 0:
			continue
		if offset + length > size:
			sys.exit('entry %s lies outside the file' % name)
		print('%s\t%d\t%d' % (name, offset, length))
EOF
) || die "cannot read $slf as an SLF library."

# Prints offset and length of entry $1, compared without case
find_entry() {
	local want name offset length
	want=$(printf '%s' "$1" | tr '[:lower:]' '[:upper:]')
	while IFS=$'\t' read -r name offset length; do
		if [ "$(printf '%s' "$name" | tr '[:lower:]' '[:upper:]')" = "$want" ]; then
			echo "$offset $length"
			return 0
		fi
	done <<<"$entries"
	return 1
}

videos=(INTRO.BIK:intro.mpg MISSILEENDING.BIK:missileending.mpg)
for video in "${videos[@]}"; do
	find_entry "${video%%:*}" >/dev/null || die "${video%%:*} not found in $slf"
done

# Use an existing intro folder in any case rather than making a second one
intro_name=$(find_nocase "$out_abs" intro) || intro_name=intro
intro_dir=$out_abs/$intro_name

if [ -z "$force" ]; then
	existing=
	for video in "${videos[@]}"; do
		[ ! -e "$intro_dir/${video#*:}" ] || existing="$existing $intro_dir/${video#*:}"
	done
	[ -z "$existing" ] || die "already converted:$existing. Use --force to overwrite."
fi

mkdir -p -- "$intro_dir" || die "cannot create $intro_dir"

tmp=
trap '[ -z "$tmp" ] || rm -f -- "$tmp"' EXIT
trap 'exit 1' INT TERM HUP

for video in "${videos[@]}"; do
	entry=${video%%:*}
	target=$intro_dir/${video#*:}
	read -r offset length <<<"$(find_entry "$entry")"
	tmp=$target.tmp
	echo "Converting $entry to $target"
	"$ffmpeg" -nostdin -hide_banner -v error -y \
		-i "subfile,,start,$offset,end,$((offset + length)),,:file:$slf" \
		-c:v mpeg1video -q:v 3 -g 15 -bf 2 -r 30 \
		-c:a mp2 -b:a 192k -ar 44100 -ac 2 \
		-f mpeg "$tmp" || die "ffmpeg could not convert $entry"
	mv -f -- "$tmp" "$target" || die "cannot write $target"
	tmp=
done
echo "Done."
