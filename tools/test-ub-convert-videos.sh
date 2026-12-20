#!/usr/bin/env bash
# Tests tools/ub-convert-videos.sh without game data.
#
# Builds a fake INTRO.SLF from two clips that ffmpeg generates (testsrc and
# sine) and runs the script against it. Everything goes to a temporary
# directory, which is removed afterwards. TMPDIR changes where it is created.
#
# Exit code: 0 = passed, 1 = failed, 77 = ffmpeg, ffprobe or the Bink decoder missing

set -u

here=$(cd -- "$(dirname -- "$0")" && pwd)
script=$here/ub-convert-videos.sh
repo=$(cd -- "$here/.." && pwd)

for tool in ffmpeg ffprobe python3; do
	command -v "$tool" >/dev/null || { echo "Missing $tool" >&2; exit 77; }
done
ffmpeg -hide_banner -decoders 2>/dev/null | grep -qw binkvideo || { echo "Missing the binkvideo decoder in ffmpeg" >&2; exit 77; }

tmp=$(mktemp -d "${TMPDIR:-/tmp}/ub-convert-videos-test.XXXXXX") || exit 1
trap 'rm -rf -- "$tmp"' EXIT

failures=0
fail() {
	echo "FAIL: $*" >&2
	failures=$((failures + 1))
}

# Runs the script, keeps its exit code in $status and its messages in $output
run() {
	output=$("$script" "$@" 2>&1)
	status=$?
}

expect_ok() {
	[ "$status" -eq 0 ] || fail "$1: exit $status, expected 0: $output"
}

# $1 = what, $2 = text the message must contain
expect_refused() {
	[ "$status" -ne 0 ] || fail "$1: exit 0, expected an error"
	case $output in
		*"$2"*) ;;
		*) fail "$1: message lacks '$2': $output" ;;
	esac
}

# Checks that $1 is an MPEG program stream with MPEG-1 video and MP2 audio
expect_mpeg() {
	local format video audio
	[ -s "$1" ] || { fail "missing output $1"; return; }
	format=$(ffprobe -v error -show_entries format=format_name -of default=nw=1:nk=1 "$1")
	video=$(ffprobe -v error -select_streams v -show_entries stream=codec_name -of default=nw=1:nk=1 "$1")
	audio=$(ffprobe -v error -select_streams a -show_entries stream=codec_name -of default=nw=1:nk=1 "$1")
	[ "$format" = mpeg ] || fail "$1: format '$format', expected mpeg"
	[ "$video" = mpeg1video ] || fail "$1: video '$video', expected mpeg1video"
	[ "$audio" = mp2 ] || fail "$1: audio '$audio', expected mp2"
}

expect_no_leftovers() {
	local left
	left=$(find "$1" -name '*.tmp*' 2>/dev/null)
	[ -z "$left" ] || fail "temporary files left: $left"
}

# Writes an SLF library $1 holding the files $3... under their base names
# in upper case, with library path $2
make_slf() {
	python3 -I - "$@" <<'EOF'
import os, struct, sys
out, libpath, files = sys.argv[1], sys.argv[2], sys.argv[3:]
def name(s):
	return s.encode('ascii').ljust(256, b'\0')
header = name(os.path.basename(out).upper()) + name(libpath)
header += struct.pack('<iiHHB3xi', len(files), len(files), 0xFFFF, 0x0200, 1, 0)
assert len(header) == 532
data, entries, offset = b'', b'', len(header)
for f in files:
	blob = open(f, 'rb').read()
	entries += name(os.path.basename(f).upper()) + struct.pack('<IIBB2xQH2x', offset, len(blob), 0, 0, 0, 0)
	data += blob
	offset += len(blob)
assert len(entries) == 280 * len(files)
with open(out, 'wb') as o:
	o.write(header + data + entries)
EOF
}

# Two short synthetic clips, no game data
clips=$tmp/clips
mkdir -p "$clips"
for clip in intro.bik missileending.bik other.bik; do
	ffmpeg -v error -f lavfi -i testsrc=size=64x48:rate=30 -f lavfi -i sine=frequency=440:sample_rate=44100 \
		-t 1 -c:v mpeg4 -c:a pcm_s16le -f matroska "$clips/$clip" || { echo "ffmpeg could not make a test clip" >&2; exit 1; }
done

# The SLF name is in lower case: the script must find it anyway
ub=$tmp/ub
mkdir -p "$ub"
make_slf "$ub/intro.slf" 'Intro\' "$clips/other.bik" "$clips/intro.bik" "$clips/missileending.bik" || exit 1
out=$tmp/out

# 1. Converts both videos into intro/ of the output directory
run "$ub" --out "$out"
expect_ok "first run"
expect_mpeg "$out/intro/intro.mpg"
expect_mpeg "$out/intro/missileending.mpg"
expect_no_leftovers "$out"

# 2. Refuses to overwrite, and leaves the files as they were
before=$(cksum "$out/intro/intro.mpg" "$out/intro/missileending.mpg")
touch -d '2000-01-01' "$out/intro/missileending.mpg"
run "$ub" --out "$out"
expect_refused "second run without --force" "--force"
after=$(cksum "$out/intro/intro.mpg" "$out/intro/missileending.mpg")
[ "$before" = "$after" ] || fail "second run without --force changed the files"
[ "$(stat -c %Y "$out/intro/missileending.mpg")" = "$(date -d '2000-01-01' +%s)" ] \
	|| fail "second run without --force touched missileending.mpg"

# 3. Overwrites with --force
run "$ub" --out "$out" --force
expect_ok "run with --force"
expect_mpeg "$out/intro/missileending.mpg"
[ "$(stat -c %Y "$out/intro/missileending.mpg")" != "$(date -d '2000-01-01' +%s)" ] \
	|| fail "--force did not rewrite missileending.mpg"
expect_no_leftovers "$out"

# 4. Without --out it writes into the UB data directory
run "$ub"
expect_ok "default output"
expect_mpeg "$ub/intro/intro.mpg"
expect_mpeg "$ub/intro/missileending.mpg"

# 5. An existing intro folder in another case is used, not a second one made
out2=$tmp/out2
mkdir -p "$out2/Intro"
run "$ub" --out "$out2"
expect_ok "existing Intro folder"
expect_mpeg "$out2/Intro/missileending.mpg"
[ ! -e "$out2/intro" ] || fail "made a second folder intro next to Intro"

# 6. An output directory inside the repository is refused
inside=$repo/ub-convert-videos-test-$$
run "$ub" --out "$inside"
expect_refused "output inside the repository" "repository"
[ ! -e "$inside" ] || { fail "created $inside"; rm -rf -- "$inside"; }

# 7. A missing entry is named, and nothing is written
broken=$tmp/broken
mkdir -p "$broken"
make_slf "$broken/INTRO.SLF" 'Intro\' "$clips/intro.bik" || exit 1
run "$broken" --out "$tmp/out-broken"
expect_refused "missing entry" "MISSILEENDING.BIK"
[ ! -e "$tmp/out-broken/intro/intro.mpg" ] || fail "missing entry: intro.mpg written anyway"

# 8. No INTRO.SLF at all
mkdir -p "$tmp/empty"
run "$tmp/empty" --out "$tmp/out-empty"
expect_refused "missing INTRO.SLF" "INTRO.SLF"

# 9. ffmpeg missing
FFMPEG=$tmp/no-such-ffmpeg run "$ub" --out "$tmp/out-noffmpeg"
expect_refused "missing ffmpeg" "ffmpeg"
[ ! -e "$tmp/out-noffmpeg/intro" ] || fail "missing ffmpeg: output written anyway"

# 10. ffmpeg without the Bink decoder
fake=$tmp/fake-ffmpeg
printf '#!/bin/sh\necho " V....D mpeg1video           MPEG-1 video"\n' >"$fake"
chmod +x "$fake"
FFMPEG=$fake run "$ub" --out "$tmp/out-nobink"
expect_refused "ffmpeg without binkvideo" "binkvideo"

# 11. Bad arguments
run
expect_refused "no arguments" "Usage"
run "$ub" --bogus
expect_refused "unknown option" "Usage"

if [ "$failures" -ne 0 ]; then
	echo "$failures check(s) failed" >&2
	exit 1
fi
echo "All checks passed"
