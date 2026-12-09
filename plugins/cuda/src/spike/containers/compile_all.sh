#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# A0 spike. Compiles every spike device unit, without linking, with the nvcc
# on PATH. Run inside a container with the repository mounted at its path.
# usage: compile_all.sh <repository> <output directory> [nvcc flags...]
repository=$1; out=$2; shift 2
spike=$repository/plugins/cuda/src/spike
boost=$repository/third_party/boost/libs/math/include
nvcc --version | tail -2 | head -1
g++ --version | head -1
for header in cuda/std/complex cuda_fp16.h thrust/version.h cub/cub.cuh; do
	found=$(find /usr/local/cuda* -path "*include/$header" 2>/dev/null | head -1)
	printf '  %-18s %s\n' "$header" "${found:-ABSENT}"
done
compile() {
	name=$1; shift
	if nvcc -c -arch=sm_75 -I "$repository/include" -I "$repository/src" \
		-I "$repository/src/backends/cpu" -I "$repository/third_party/half/include" \
		-I "$spike" -I "$spike/.." "$@" -o "$out/$name.o" > "$out/$name.log" 2>&1
	then
		printf '  %-34s compiles (%s warnings)\n' "$name" "$(grep -c -i 'warning' "$out/$name.log")"
	else
		printf '  %-34s ERROR: %s\n' "$name" "$(grep -m1 -i 'error' "$out/$name.log" | cut -c1-150)"
	fi
}
config="-include $spike/cuda/portable_configuration.hpp"
for std in "$@"; do
	echo "with $std:"
	compile e1_one_header $std $config "$spike/bare/e1_one_header.cu"
	compile e2_half $std "$spike/bare/e2_half.cu"
	compile e2_math $std -diag-suppress 20011,20014 "$spike/bare/e2_math.cu"
	compile e3_philox_array $std "$spike/bare/e3_philox.cu"
	compile e3_philox_array_relaxed $std --expt-relaxed-constexpr "$spike/bare/e3_philox.cu"
	compile e3_philox_plain $std -DSPIKE_PHILOX_PLAIN_BLOCK "$spike/bare/e3_philox.cu"
	compile e4_boost $std -I "$boost" "$spike/bare/e4_boost.cu"
	compile e4_boost_enabled $std -I "$boost" -DBOOST_MATH_ENABLE_CUDA "$spike/bare/e4_boost.cu"
	compile add_launch_table $std $config "$spike/add_launch_table.cu"
	compile floor_divide_launch_table $std $config "$spike/floor_divide_launch_table.cu"
	compile copy_launch_table $std $config "$spike/copy_launch_table.cu"
done
