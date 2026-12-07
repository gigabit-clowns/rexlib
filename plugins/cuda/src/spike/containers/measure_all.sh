#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# A0 spike, E8. Inside a container: compiles the measured units with the
# nvcc on PATH for two architecture lists and prints time and sizes.
# usage: measure_all.sh <repository> <units directory> <output directory>
repository=$1; units=$2; out=$3
spike=$repository/plugins/cuda/src/spike
nvcc --version | tail -2 | head -1
echo "architectures: $(nvcc --list-gpu-code | tr '\n' ' ')"
for unit in $units/e8_add.cu $units/e8_exp.cu $units/e8_pow.cu $spike/copy_launch_table.cu $units/e8_arithmetic.cu; do
	for arch in sm_75 all-major; do
		object=$out/$(basename $unit .cu).$arch.o
		start=$(date +%s.%N)
		if nvcc -std=c++20 -c -O3 -arch=$arch -I $repository/include -I $spike -I $spike/.. \
			-include $spike/cuda/portable_configuration.hpp $unit -o $object > $object.log 2>&1
		then
			end=$(date +%s.%N)
			printf '%-22s %-10s %6.1f s  object %8d  %s native images, %s warnings\n' \
				"$(basename $unit)" "$arch" "$(echo "$end - $start" | bc)" \
				"$(stat -c %s $object)" \
				"$(strings $object | grep -c '^\.nv\.info$' || true)" "$(grep -c -i warning $object.log)"
		else
			printf '%-22s %-10s FAILED: %s\n' "$(basename $unit)" "$arch" "$(grep -m1 -i error $object.log | cut -c1-140)"
		fi
	done
done
