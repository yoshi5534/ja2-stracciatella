#!/usr/bin/env bash
# Runs the touch self tests in all variants. Usage: touchtest.sh <build-dir> <ja2-game-dir> <ub-data-dir>
set -u
[ $# -eq 3 ] || { echo "Usage: $0 <build-dir> <ja2-game-dir> <ub-data-dir>" >&2; exit 1; }
dir=$(cd -- "$(dirname -- "$0")" && pwd)
failed=0
run() { # <name> <test> [ENV=value...]
	local name=$1 test=$2; shift 2
	if env "$@" "$dir/selftest.sh" "$build" "$ja2" "$ub" "$test" > /dev/null 2>&1; then echo "ok   $name"; else echo "FAIL $name"; failed=1; fi
}
build=$1 ja2=$2 ub=$3
run buttons touchbar JA2_TOUCH_WHERE=0.5
run after touch JA2_TOUCH_WHERE=0.5 JA2_TOUCH_AFTER=1
run after-quick touch JA2_TOUCH_WHERE=0.5 JA2_TOUCH_AFTER=1 JA2_TOUCH_QUICK=1
run new-turn touch JA2_TOUCH_WHERE=0.5 JA2_TOUCH_TURN=1
for w in 0.15 0.5 0.95; do run "repeat-$w" touch JA2_TOUCH_WHERE=$w; done
run scroll touch JA2_TOUCH_WHERE=0.5 JA2_TOUCH_SCROLL=1
run scroll-late touch JA2_TOUCH_WHERE=0.5 JA2_TOUCH_LATE=1
run crouch touch JA2_TOUCH_WHERE=0.15 JA2_TOUCH_CROUCH=1
run tap-away touch JA2_TOUCH_WHERE=0.5 JA2_TOUCH_AWAY=1
run cancel touch JA2_TOUCH_WHERE=0.5 JA2_TOUCH_CANCEL=1
exit $failed
