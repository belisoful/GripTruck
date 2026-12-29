#!/bin/sh
# Merges the clang profiles of a coverage build's test run and reports the line coverage of src/ and include/.
# Fails when the total is below GRIPTRUCK_COVERAGE_MIN (CMakeCache.txt), or below the second argument.
#
#   scripts/coverage.sh build/coverage [minimum-percent]
set -eu

build="${1:?usage: coverage.sh <build-dir> [minimum]}"
minimum="${2:-$(sed -n 's/^GRIPTRUCK_COVERAGE_MIN:STRING=//p' "$build/CMakeCache.txt")}"
root="$(cd "$(dirname "$0")/.." && pwd)"
tests="$build/tests/griptruck_core_tests"

# Only profiles written after the last build count. Older ones belong to earlier binaries.
profiles="$(find "$build" -name '*.profraw' -newer "$tests")"
if [ -z "$profiles" ]; then
	echo "no .profraw files under $build; run ctest in a coverage build first" >&2
	exit 1
fi
tool() { xcrun -f "$1" 2>/dev/null || command -v "$1"; }
# shellcheck disable=SC2086
"$(tool llvm-profdata)" merge -sparse $profiles -o "$build/coverage.profdata"
"$(tool llvm-cov)" report "$tests" -instr-profile="$build/coverage.profdata" "$root/src" "$root/include"
lines="$("$(tool llvm-cov)" export "$tests" -instr-profile="$build/coverage.profdata" -summary-only "$root/src" "$root/include" |
	python3 -c 'import json, sys; print(json.load(sys.stdin)["data"][0]["totals"]["lines"]["percent"])')"
echo "line coverage: ${lines}% (minimum ${minimum}%)"
awk -v have="$lines" -v need="$minimum" 'BEGIN { exit (have + 0 >= need + 0) ? 0 : 1 }' || {
	echo "coverage is below the minimum" >&2
	exit 1
}
