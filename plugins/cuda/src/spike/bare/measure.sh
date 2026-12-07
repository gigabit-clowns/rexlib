#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
#
# A0 spike, E6 and E8. Compiles one device unit and prints one line: label,
# wall seconds, peak memory of the whole compile (its control group's, since
# nvcc runs children), object size, kernel image size and kernel count.
# usage: measure.sh <toolkit root> <label> <source.cu> [nvcc flags...]
set -u
toolkit=$1; label=$2; source=$3; shift 3
here=$(cd "$(dirname "$0")" && pwd)
spike=$(cd "$here/.." && pwd)
root=$(cd "$here/../../../../.." && pwd)
out=${MEASURE_OUT:-/tmp/rexlib-a0/e8}
object=$out/$(basename "$source" .cu).$label.o
start=$(date +%s.%N)
peak=$(systemd-run --user --scope -q -p MemoryMax=14G -p MemorySwapMax=0 bash -c '
	"$0" -ccbin g++-12 -std=c++20 -c -I "$1/include" -I "$2" -I "$2/.." \
		-include "$2/cuda/portable_configuration.hpp" "$3" -o "$4" "${@:5}" \
		> "$4.log" 2>&1 || echo FAILED >> "$4.log"
	cat "/sys/fs/cgroup$(cut -d: -f3 /proc/self/cgroup)/memory.peak"
' "$toolkit/bin/nvcc" "$root" "$spike" "$source" "$object" "$@" 2>/dev/null)
end=$(date +%s.%N)
if grep -q FAILED "$object.log"; then
	printf '%-34s FAILED: %s\n' "$label" "$(grep -m1 -i error "$object.log" | cut -c1-120)"
	exit 1
fi
image=$(readelf -SW "$object" | awk '$2 == ".nv_fatbin" || $3 == ".nv_fatbin" { for (i = 1; i <= NF; i++) if ($i == "PROGBITS") print strtonum("0x" $(i + 3)) }')
kernels=$("$toolkit/bin/cuobjdump" -symbols "$object" 2>/dev/null | awk '/^symbols:|^ELF file|\.cubin|Fatbin/ { files++ } /STT_FUNC/ && /kernel/ { n++ } END { print n + 0 }')
images=$("$toolkit/bin/cuobjdump" -lelf "$object" 2>/dev/null | grep -c "ELF file")
printf '%-34s %6.1f s  %6.0f MB peak  object %8d  kernel image %8d  %s kernels over %s native images\n' \
	"$label" "$(echo "$end - $start" | bc)" "$(echo "$peak / 1048576" | bc)" \
	"$(stat -c %s "$object")" "${image:-0}" "$kernels" "$images"
