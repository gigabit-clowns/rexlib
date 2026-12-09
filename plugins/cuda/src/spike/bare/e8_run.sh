#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# A0 spike, E8. The measurement matrix for one toolkit.
# usage: e8_run.sh <toolkit root>
toolkit=$1
here=$(cd "$(dirname "$0")" && pwd)
units=/tmp/rexlib-a0/e8
from75="-gencode arch=compute_75,code=sm_75 -gencode arch=compute_80,code=sm_80 -gencode arch=compute_90,code=sm_90 -gencode arch=compute_100,code=sm_100 -gencode arch=compute_120,code=sm_120 -gencode arch=compute_120,code=compute_120"
run() { "$here/measure.sh" "$toolkit" "$@"; }
for unit in $units/e8_add.cu $units/e8_exp.cu $units/e8_pow.cu $here/../copy_launch_table.cu $units/e8_arithmetic.cu; do
	echo "== $(basename $unit)"
	run 75+intermediate "$unit" -O3 -arch=sm_75
	run 86+intermediate "$unit" -O3 -arch=sm_86
	run 86-native-only "$unit" -O3 -gencode arch=compute_86,code=sm_86
	run all-major "$unit" -O3 -arch=all-major -Wno-deprecated-gpu-targets
	run 75-80-90-100-120+intermediate "$unit" -O3 $from75
	run 86+intermediate-debug "$unit" -g -arch=sm_86
done
echo "== one unit per operation, 86+intermediate"
for name in add subtract multiply divide floor_divide modulo negate sign abs; do
	run 86+intermediate "$units/e8_$name.cu" -O3 -arch=sm_86
done
echo "== one unit per operation, all-major"
for name in add subtract multiply divide floor_divide modulo negate sign abs; do
	run all-major "$units/e8_$name.cu" -O3 -arch=all-major -Wno-deprecated-gpu-targets
done
