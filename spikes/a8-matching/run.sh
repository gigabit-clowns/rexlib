#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
#
# A8 WP4, the matching spike: build, test the tensor-core units, check
# against the host reference, run compute-sanitizer, sweep, and write
# results/<gpu>-<date>.md (the one file to send back) with the CSV beside
# it.
#
#   ./run.sh            the full sweep
#   ./run.sh --quick    the base case and the correlation, in a few minutes
#
# Environment, all optional:
#   BUILD_DIR             the build directory (default: build/ beside this file)
#   CUDA_ARCHITECTURES    CMAKE_CUDA_ARCHITECTURES (default: native)
#   CMAKE_ARGS            more configure arguments, such as
#                         "-DCMAKE_CUDA_COMPILER=/usr/local/cuda/bin/nvcc"
#   JOBS                  parallel build jobs (default: 4)
#   SANITIZE=0            skip compute-sanitizer
#   CUDA_VISIBLE_DEVICES  the GPU to measure: the spike uses the first visible

set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
quick=""
for argument in "$@"; do
	case "$argument" in
		--quick) quick="--quick" ;;
		*) echo "unknown argument: $argument" >&2; exit 2 ;;
	esac
done

build="${BUILD_DIR:-$here/build}"
architectures="${CUDA_ARCHITECTURES:-native}"
# shellcheck disable=SC2086
cmake -S "$here" -B "$build" -DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_CUDA_ARCHITECTURES="$architectures" ${CMAKE_ARGS:-}
cmake --build "$build" -j "${JOBS:-4}"
spike="$build/a8_match"

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

"$spike" info > "$work/info.txt"
smi() { nvidia-smi "$@" 2>/dev/null || echo "(nvidia-smi failed)"; }
name="$(sed -n 's/^- GPU: //p' "$work/info.txt")"
slug="$(printf '%s' "$name" | tr -c 'A-Za-z0-9' '-' | sed 's/--*/-/g; s/^-//; s/-$//')"
date="$(date +%Y-%m-%d)"
mkdir -p "$here/results"
out="$here/results/$slug-$date${quick:+-quick}"
# A report already there is kept: the next one takes a number.
base="$out"
count=2
while [ -e "$out.md" ] || [ -e "$out.csv" ]; do
	out="$base-$count"
	count=$((count + 1))
done

cache_value() { sed -n "s/^$1:[A-Z]*=//p" "$build/CMakeCache.txt" | head -n 1; }
nvcc="$(cache_value CMAKE_CUDA_COMPILER)"
cxx="$(cache_value CMAKE_CXX_COMPILER)"

# Each tensor-core unit computes a small product in a process of its own:
# an instruction the card does not run must not take the rest with it.
echo "== tensor-core units" >&2
without=""
: > "$work/units.txt"
for unit in tf32 f64; do
	set +e
	"$spike" unit "$unit" > "$work/unit.txt" 2>&1
	status=$?
	set -e
	case "$status" in
		0) echo "- $unit: built, and a small product is right" >> "$work/units.txt" ;;
		3) echo "- $unit: not built for this architecture" >> "$work/units.txt" ;;
		*)
			echo "- $unit: built, but FAILED its small product (left out): $(tail -n 1 "$work/unit.txt")" >> "$work/units.txt"
			without="$without --without-$unit"
			;;
	esac
done
cat "$work/units.txt" >&2

echo "== check against the host reference" >&2
set +e
# shellcheck disable=SC2086
"$spike" check $without > "$work/check.txt" 2>&1
check_status=$?
set -e
tail -n 1 "$work/check.txt" >&2

echo "== compute-sanitizer" >&2
sanitizer="$(command -v compute-sanitizer || true)"
if [ -z "$sanitizer" ] && [ -x "$(dirname "$nvcc")/compute-sanitizer" ]; then
	sanitizer="$(dirname "$nvcc")/compute-sanitizer"
fi
: > "$work/sanitizer.txt"
if [ "${SANITIZE:-1}" = "0" ]; then
	echo "skipped (SANITIZE=0)" > "$work/sanitizer.txt"
elif [ -z "$sanitizer" ]; then
	echo "skipped: compute-sanitizer not found" > "$work/sanitizer.txt"
else
	for tool in memcheck racecheck synccheck; do
		# shellcheck disable=SC2086
		summary="$("$sanitizer" --tool "$tool" "$spike" sanitize $without 2>&1 \
			| grep -E 'ERROR SUMMARY|RACECHECK SUMMARY' | sed 's/^=* *//' | head -n 1 || true)"
		echo "- $tool, every variant at a small size: ${summary:-no summary (failed to run)}" >> "$work/sanitizer.txt"
	done
fi
cat "$work/sanitizer.txt" >&2

echo "== sweep" >&2
smi -q -d CLOCK,POWER,TEMPERATURE > "$work/smi-before.txt"
SECONDS=0
# shellcheck disable=SC2086
"$spike" sweep $quick $without --csv "$work/results.csv" | tee "$work/body.md" \
	| grep -E '^###' >&2
sweep_seconds="$SECONDS"
smi -q -d PERFORMANCE,CLOCK,TEMPERATURE > "$work/smi-after.txt"

commit="$(git -C "$here" rev-parse --short HEAD 2>/dev/null || echo unknown)"
if [ -n "$(git -C "$here" status --porcelain -- . 2>/dev/null)" ]; then
	commit="$commit (with local changes)"
fi

{
	echo "# A8 matching spike: $name, $date${quick:+ (quick)}"
	echo
	echo "## Machine"
	echo
	cat "$work/info.txt"
	echo "- Driver: $(smi --query-gpu=driver_version --format=csv,noheader | head -n 1)"
	echo "- Power limit: $(smi --query-gpu=power.limit --format=csv,noheader | head -n 1)"
	echo "- Toolkit: $("$nvcc" --version | tail -n 2 | tr '\n' ' ')"
	echo "- Host compiler: $("$cxx" --version | head -n 1)"
	echo "- CMake: $(cmake --version | head -n 1)"
	echo "- Architectures: $architectures"
	echo "- Commit: $commit"
	echo "- Host: $(uname -srm)"
	echo "- The sweep took: $sweep_seconds s"
	echo
	echo "## Tensor-core units"
	echo
	cat "$work/units.txt"
	echo
	echo "## Check"
	echo
	if [ "$check_status" -ne 0 ]; then
		echo "**THE CHECK FAILED: the timings below are of wrong results.**"
		echo
	fi
	echo "<details><summary>$(tail -n 1 "$work/check.txt")</summary>"
	echo
	cat "$work/check.txt"
	echo
	echo "</details>"
	echo
	echo "## compute-sanitizer"
	echo
	cat "$work/sanitizer.txt"
	echo
	echo "## Sweep"
	cat "$work/body.md"
	echo
	echo "## nvidia-smi before the sweep"
	echo
	echo '```'
	cat "$work/smi-before.txt"
	echo '```'
	echo
	echo "## nvidia-smi after the sweep (throttle reasons)"
	echo
	echo '```'
	cat "$work/smi-after.txt"
	echo '```'
	echo
	echo "## CSV"
	echo
	echo '```csv'
	cat "$work/results.csv"
	echo '```'
} > "$out.md"
cp "$work/results.csv" "$out.csv"

echo >&2
echo "Send back: $out.md" >&2
exit "$check_status"
