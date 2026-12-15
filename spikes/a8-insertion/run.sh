#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
#
# A8 WP1, the insertion spike: build, check against the CPU reference, run
# compute-sanitizer, sweep, and write results/<gpu>-<date>.md (the one file
# to send back) with the same CSV beside it.
#
#   ./run.sh            the full sweep
#   ./run.sh --quick    a few cases, to try the machine in a minute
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
spike="$build/a8_spike"

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

"$spike" info > "$work/info.txt"
value() { sed -n "s/^$1=//p" "$work/info.txt"; }
name="$(value name)"
bus="$(value pci_bus_id)"
slug="$(printf '%s' "$name" | tr -c 'A-Za-z0-9' '-' | sed 's/--*/-/g; s/^-//; s/-$//')"
date="$(date +%Y-%m-%d)"
mkdir -p "$here/results"
out="$here/results/$slug-$date${quick:+-quick}"

cache_value() { sed -n "s/^$1:[A-Z]*=//p" "$build/CMakeCache.txt" | head -n 1; }
nvcc="$(cache_value CMAKE_CUDA_COMPILER)"
cxx="$(cache_value CMAKE_CXX_COMPILER)"

echo "== check against the CPU reference" >&2
set +e
"$spike" check > "$work/check.txt" 2>&1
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
	run_tool() {
		local tool="$1" variant="$2" summary
		summary="$("$sanitizer" --tool "$tool" "$spike" sanitize "$variant" 2>&1 \
			| grep -E 'ERROR SUMMARY|RACECHECK SUMMARY' | sed 's/^=* *//' | head -n 1 || true)"
		echo "- $tool $variant: ${summary:-no summary (failed to run)}" >> "$work/sanitizer.txt"
	}
	for variant in S0 S1 S2 S3 S3c "S3/16^3/256" "S3c/16^3/256"; do
		run_tool memcheck "$variant"
	done
	for variant in S3 S3c "S3c/8^3/256"; do
		run_tool racecheck "$variant"
		run_tool synccheck "$variant"
	done
fi
cat "$work/sanitizer.txt" >&2

echo "== sweep" >&2
smi() { nvidia-smi -i "$bus" "$@" 2>/dev/null || nvidia-smi "$@" 2>/dev/null || echo "(nvidia-smi failed)"; }
smi -q -d CLOCK,POWER,TEMPERATURE > "$work/smi-before.txt"
"$spike" sweep $quick "$work"
smi -q -d PERFORMANCE,CLOCK,TEMPERATURE > "$work/smi-after.txt"

commit="$(git -C "$here" rev-parse --short HEAD 2>/dev/null || echo unknown)"
if [ -n "$(git -C "$here" status --porcelain -- . 2>/dev/null)" ]; then
	commit="$commit (with local changes)"
fi

{
	echo "# A8 insertion spike: $name, $date${quick:+ (quick)}"
	echo
	echo "## Machine"
	echo
	echo '```'
	cat "$work/info.txt"
	echo "driver=$(smi --query-gpu=driver_version --format=csv,noheader | head -n 1)"
	echo "power_limit=$(smi --query-gpu=power.limit --format=csv,noheader | head -n 1)"
	echo "toolkit=$("$nvcc" --version | tail -n 2 | tr '\n' ' ')"
	echo "host_compiler=$("$cxx" --version | head -n 1)"
	echo "cmake=$(cmake --version | head -n 1)"
	echo "architectures=$architectures"
	echo "commit=$commit"
	echo "host=$(uname -srm)"
	echo '```'
	echo
	echo "## Check"
	echo
	if [ "$check_status" -ne 0 ]; then
		echo "**THE CHECK FAILED: the timings below are of wrong results.**"
		echo
	fi
	cat "$work/check.txt"
	echo
	echo "## compute-sanitizer"
	echo
	cat "$work/sanitizer.txt"
	echo
	echo "## Sweep"
	echo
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
