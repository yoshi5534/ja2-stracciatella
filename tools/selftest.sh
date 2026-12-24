#!/usr/bin/env bash
# Runs a self test of the game without a window, using the original game data.
#
# Needs a build with WITH_UNITTESTS. The tests are in src/game/SelfTest.cc.
# Everything the game writes goes to a temporary home directory, which is
# removed afterwards. SELFTEST_TMP changes where that directory is created.
# The game log of a failed test stays there, as <test>-<date>.log.
#
# SELFTEST_TOUCH=1 runs the test in touch mode (JA2_SELFTEST_TOUCH=1): every
# input is a tap, and a key pressed by the test fails it.
#
# Exit code: 0 = passed, 1 = failed, 77 = data missing

set -u

if [ $# -lt 4 ] || [ $# -gt 5 ]; then
	echo "Usage: $0 <build-dir> <ja2-game-dir> <ub-data-dir|-> <test> [savegame.sav]" >&2
	exit 1
fi

# Absolute path of an existing directory
abs_dir() {
	(cd -- "$1" 2>/dev/null && pwd)
}

# Quote a string for JSON
json_string() {
	local s=${1//\\/\\\\}
	printf '"%s"' "${s//\"/\\\"}"
}

missing() {
	echo "Missing $1" >&2
	exit 77
}

# tools/check-package.sh with packages built here: one in order (with the
# editor.slf, empty.slf and test clip that packages hold), one without the mod,
# ones with original data (a video, Data-UB, a .smk, a .slf), one with a
# foreign file in the mod, and an AppImage in order. Needs neither a game build nor game data, only zip.
run_check_package() {
	local script tmp_root home status expected name
	script=$(abs_dir "$(dirname -- "$0")")/check-package.sh
	[ -f "$script" ] || { echo "Self test 'check-package' failed, no script: $script" >&2; exit 1; }
	command -v zip > /dev/null || missing "zip"
	tmp_root=${SELFTEST_TMP:-$1/selftest-tmp}
	mkdir -p -- "$tmp_root" && tmp_root=$(abs_dir "$tmp_root") && home=$(mktemp -d "$tmp_root/selftest.XXXXXX") || exit 1
	trap 'rm -rf -- "$home"; rmdir -- "$tmp_root" 2>/dev/null' EXIT

	# Name of the package, then its files
	make_zip() {
		local zip=$home/$1.zip dir=$home/$1
		shift
		local file
		for file in "$@"; do
			mkdir -p -- "$dir/${file%/*}" && printf '{}\n' > "$dir/$file" || exit 1
		done
		(cd -- "$dir" && zip -qr "$zip" .) || exit 1
	}
	make_zip good mods/unfinished-business/manifest.json mods/unfinished-business/data/x.json \
		externalized/editor.slf unittests/data/empty.slf unittests/video/testclip.mpg
	make_zip no-mod mods/other/manifest.json
	make_zip video mods/unfinished-business/manifest.json mods/unfinished-business/data/x.json intro/intro.mpg
	make_zip foreign mods/unfinished-business/manifest.json mods/unfinished-business/data/MAPS.SLF
	make_zip data-ub mods/unfinished-business/manifest.json Data-UB/readme.json
	make_zip smk mods/unfinished-business/manifest.json Data/Intro/Rebel_cr.SMK
	make_zip slf mods/unfinished-business/manifest.json Data/MAPS.SLF
	# An AppImage that unpacks the mod, given with a relative path as in the CI
	cat > "$home/good.AppImage" <<-'EOF'
	#!/usr/bin/env bash
	[ "$1" = --appimage-extract ] || exit 1
	mkdir -p squashfs-root/usr/share/ja2/mods/unfinished-business &&
		printf '{}\n' > squashfs-root/usr/share/ja2/mods/unfinished-business/manifest.json
	EOF
	chmod +x "$home/good.AppImage" || exit 1

	for name in good:0 no-mod:1 video:1 foreign:1 data-ub:1 smk:1 slf:1 usage:2 appimage:0; do
		expected=${name#*:}
		name=${name%:*}
		if [ "$name" = usage ]; then
			bash "$script" > "$home/output.txt" 2>&1
		elif [ "$name" = appimage ]; then
			(cd -- "$home" && bash "$script" good.AppImage) > "$home/output.txt" 2>&1
		else
			bash "$script" "$home/$name.zip" > "$home/output.txt" 2>&1
		fi
		status=$?
		if [ $status -ne "$expected" ]; then
			echo "Self test 'check-package' failed: $name gives $status, expected $expected" >&2
			cat "$home/output.txt" >&2
			exit 1
		fi
	done
	echo "SELFTEST PASS check-package"
	exit 0
}

if [ "$4" = check-package ]; then
	run_check_package "$1"
fi

build=$(abs_dir "$1") && [ -x "$build/ja2" ] || { echo "No ja2 executable in: $1" >&2; exit 1; }
game_dir=$(abs_dir "$2") || missing "JA2 game directory: $2"
ub_dir=
if [ "$3" != - ]; then
	ub_dir=$(abs_dir "$3") || missing "Unfinished Business data directory: $3"
fi
test_name=$4
save=${5:-}
if [ -n "$save" ] && [ ! -f "$save" ]; then
	missing "savegame: $save"
fi

touch_only=
if [ "${SELFTEST_TOUCH:-}" = 1 ]; then
	touch_only=1
	echo "SELFTEST $test_name: touch only"
fi

tmp_root=${SELFTEST_TMP:-$build/selftest-tmp}
mkdir -p -- "$tmp_root" && tmp_root=$(abs_dir "$tmp_root") && home=$(mktemp -d "$tmp_root/selftest.XXXXXX") || exit 1
trap 'rm -rf -- "$home"; rmdir -- "$tmp_root" 2>/dev/null' EXIT
mkdir -p "$home/.ja2/SavedGames" "$home/tmp" || exit 1

# Write the settings, with or without Unfinished Business. ja2-next-to-ub is
# Jagged Alliance 2 with the folder of Unfinished Business set, as with a
# Data-UB next to Data on the iPad, which Jagged Alliance 2 leaves alone.
write_settings() {
	printf '{\n\t"game_dir": %s,\n' "$(json_string "$game_dir")"
	if [ "$1" = ub ]; then
		printf '\t"mods": ["unfinished-business"],\n'
	fi
	if [ "$1" = ub ] || [ "$1" = ja2-next-to-ub ]; then
		printf '\t"unfinished_business_dir": %s,\n' "$(json_string "$ub_dir")"
	fi
	printf '\t"resversion": "ENGLISH",\n\t"nosound": true\n}\n'
} > "$home/.ja2/ja2.json"

# The videos of Unfinished Business. The data folder of the temporary home
# comes before all other game data, so the tests do not depend on converted
# videos in the real data.
test_clip() {
	local clip
	clip=$(abs_dir "$(dirname -- "$0")/../assets/unittests/video")/testclip.mpg
	[ -f "$clip" ] || { echo "No test clip: $clip" >&2; exit 1; }
	mkdir -p "${1%/*}" && cp -- "$clip" "$1" || exit 1
}

# The crash of the helicopter plays on the way to the first sector. Every test
# but helicrash gets a broken video, which the game skips.
crash_video=$home/.ja2/data/intro/intro.mpg
if [ "$test_name" = helicrash ]; then
	test_clip "$crash_video"
else
	mkdir -p "${crash_video%/*}" && printf 'not a video\n' > "$crash_video" || exit 1
fi

# The video of the end
ending_video=$home/.ja2/data/intro/missileending.mpg
case $test_name in
	ending|missileswitch)
		# A broken video, which the end skips
		mkdir -p "${ending_video%/*}" && printf 'not a video\n' > "$ending_video" || exit 1
		;;
	ending-video)
		# The test clip stands for the video of Unfinished Business
		if [ -z "$ub_dir" ]; then
			echo "Skipped: $test_name needs the Unfinished Business data" >&2
			exit 77
		fi
		test_clip "$ending_video"
		;;
	ending-missing)
		# Needs data without the video
		if [ -n "$ub_dir" ] && [ -n "$(find "$ub_dir" -maxdepth 2 -ipath "$ub_dir/intro/missileending.mpg" -print -quit)" ]; then
			echo "Skipped: the Unfinished Business data holds intro/missileending.mpg" >&2
			exit 77
		fi
		;;
esac

save_name=
if [ -n "$save" ]; then
	save_name=$(basename -- "$save")
	save_name=${save_name%.*}
	cp -- "$save" "$home/.ja2/SavedGames/$save_name.sav" || exit 1
fi

# Run one test and end the script if it fails
run_test() {
	HOME=$home TMPDIR=$home/tmp \
		SDL_VIDEO_DRIVER=offscreen SDL_AUDIO_DRIVER=dummy \
		JA2_SELFTEST=$1 JA2_SELFTEST_SAVE=$save_name JA2_SELFTEST_ISOLATED=1 JA2_SELFTEST_TOUCH=$touch_only \
		timeout -k 10 300 ./ja2 > "$home/output.txt" 2>&1
	local status=$?

	grep '^SELFTEST ' "$home/output.txt"
	if [ $status -eq 0 ] && grep -qxF "SELFTEST PASS $1" "$home/output.txt"; then
		return
	fi

	if [ $status -eq 124 ] || [ $status -eq 137 ]; then
		echo "Self test '$1' timed out" >&2
	else
		echo "Self test '$1' failed, the game exited with code $status" >&2
	fi
	if [ -s "$home/tmp/ja2.log" ]; then
		tail -n 40 "$home/tmp/ja2.log" >&2
		local kept
		kept=$tmp_root/$1-$(date +%Y%m%d-%H%M%S)-$$.log
		cp -- "$home/tmp/ja2.log" "$kept" && echo "Game log kept: $kept" >&2
	else
		tail -n 40 "$home/output.txt" >&2
	fi
	exit 1
}

# Unfinished Business chosen with an empty data folder: the game ends with the
# message about the missing data in both languages (on iOS in the error dialog)
run_ub_data_missing() {
	mkdir -p "$home/empty-ub" || exit 1
	ub_dir=$home/empty-ub
	write_settings ub || exit 1
	# The game aborts: no core dump, and no note of the shell about it
	(
		ulimit -c 0
		HOME=$home TMPDIR=$home/tmp \
			SDL_VIDEO_DRIVER=offscreen SDL_AUDIO_DRIVER=dummy \
			JA2_SELFTEST=boot JA2_SELFTEST_ISOLATED=1 \
			timeout -k 10 60 ./ja2 > "$home/output.txt" 2>&1
	) 2>/dev/null
	local status=$?

	if [ $status -eq 124 ] || [ $status -eq 137 ]; then
		echo "Self test '$test_name' timed out" >&2
		exit 1
	fi
	# It ends through the termination handler (on iOS the error dialog), not
	# with some other failure before or after the message
	if [ $status -ne 134 ] && ! grep -qF "Game has been terminated" "$home/tmp/ja2.log" 2>/dev/null; then
		echo "Self test '$test_name' failed, the game did not end through the termination handler (exit $status)" >&2
		tail -n 40 "$home/output.txt" >&2
		exit 1
	fi
	local half
	for half in "Unfinished Business data not found" "Keine Daten von Unfinished Business"; do
		if ! cat "$home/output.txt" "$home/tmp/ja2.log" 2>/dev/null | grep -qF "$half"; then
			echo "Self test '$test_name' failed, no message: $half" >&2
			tail -n 40 "$home/output.txt" >&2
			exit 1
		fi
	done
	echo "SELFTEST PASS $test_name"
	exit 0
}

# A restart with saves of both games in one folder, as on the iPad: Jagged
# Alliance 2 and Unfinished Business save, then each loads its own in a new
# process and refuses that of the other
run_restart() {
	[ -n "$ub_dir" ] || missing "Unfinished Business data directory, $test_name needs it"
	write_settings ja2-next-to-ub || exit 1
	run_test restart-save
	write_settings ub || exit 1
	run_test restart-save
	local name
	for name in restart-ja2 restart-ub QuickSave UBQuickSave; do
		if [ ! -f "$home/.ja2/SavedGames/$name.sav" ]; then
			echo "Self test '$test_name' failed, no $name.sav after saving in both games" >&2
			ls -l "$home/.ja2/SavedGames" >&2
			exit 1
		fi
	done
	write_settings ja2-next-to-ub || exit 1
	run_test restart-load
	write_settings ub || exit 1
	run_test restart-load
	echo "SELFTEST PASS $test_name"
	exit 0
}

cd -- "$build" || exit 1
if [ "$test_name" = ub-data-missing ]; then
	run_ub_data_missing
elif [ "$test_name" = restart ]; then
	run_restart
elif [ "$test_name" = ubsave-refused ]; then
	# Jagged Alliance 2 gets a save that Unfinished Business has just written
	[ -n "$ub_dir" ] || missing "Unfinished Business data directory, $test_name needs it"
	write_settings ub || exit 1
	run_test ubsave
	write_settings ja2 || exit 1
elif [ -n "$ub_dir" ]; then
	write_settings ub || exit 1
else
	write_settings ja2 || exit 1
fi
run_test "$test_name"
