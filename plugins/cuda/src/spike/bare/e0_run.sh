#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# A0 spike, E0. usage: e0_run.sh <toolkit root> <tag>
set -u
toolkit=$1; tag=$2
here=$(cd "$(dirname "$0")" && pwd)
out=/tmp/rexlib-a0/bare
try() {
	name=$1; shift
	if "$toolkit/bin/nvcc" -ccbin g++-12 "$@" "$here/e0_architecture.cu" -o "$out/e0_${tag}_$name" > "$out/e0_${tag}_$name.log" 2>&1; then
		warnings=$(grep -c -i warning "$out/e0_${tag}_$name.log")
		result=$(CUDA_CACHE_DISABLE=1 LD_LIBRARY_PATH="$toolkit/lib64" "$out/e0_${tag}_$name" 2>&1 | tail -1)
		printf '%-34s %s (%s warnings, %s bytes)\n' "$*" "$result" "$warnings" "$(stat -c %s "$out/e0_${tag}_$name")"
	else
		printf '%-34s DOES NOT BUILD: %s\n' "$*" "$(grep -m1 -i -E 'error|fatal' "$out/e0_${tag}_$name.log" | cut -c1-120)"
	fi
}
try default
try sm75 -arch=sm_75
try sm86 -arch=sm_86
try allmajor -arch=all-major
try all -arch=all
try ptx75 -gencode arch=compute_75,code=compute_75
try ptx86 -gencode arch=compute_86,code=compute_86
try sass75only -gencode arch=compute_75,code=sm_75
try sass80only -gencode arch=compute_80,code=sm_80
