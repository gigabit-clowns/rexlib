#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
#
# A8 WP4, optional: run the kernel artifact of T2-RELION (Fu et al.,
# SC '25, doi:10.1145/3712285.3759824) on this machine, for its speedups
# beside those of the paper's figure 7. Outside the spike's portability
# rule: it needs the network, CMake 3.27 or later, 12 GB of disk and git
# (its build fetches NVTX).
#
# The artifact's code (Zenodo 16939597, CC-BY-4.0) and data (Zenodo
# 15283628) are downloaded and checked against the MD5 sums recorded here;
# nothing of them is kept in this repository, and the artifact's own fetch
# script is not run.
#
#   ./t2-artifact.sh
#
# Environment, all optional:
#   T2_DATA     where the 4.5 GB archive and its 6.7 GB of data are kept
#               (default: ~/Datasets/t2-relion-kernel)
#   T2_BUILD    the scratch directory for the code and its build
#               (default: build-t2/ beside this file)
#   T2_SAMPLES  inputs per iteration, -d (default: 20; the paper used 1000)
#   T2_TIMES    repetitions per kernel, -t (default: 20)
#   CUDA_ARCHITECTURES, CMAKE_ARGS, JOBS as run.sh
#
# It writes <T2_BUILD>/<gpu>.csv and prints, per iteration of the
# refinement, the median speedup of each of the artifact's five variants
# over RELION's kernel.

set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
data="${T2_DATA:-$HOME/Datasets/t2-relion-kernel}"
build="${T2_BUILD:-$here/build-t2}"
code_url="https://zenodo.org/records/16939597/files/T2-RELION-kernel.zip?download=1"
code_md5="1f7658bbc97d52a10a9f0bb78f8f77e7"
data_url="https://zenodo.org/records/15283628/files/diff_cal_kernel_data.zip?download=1"
data_md5="f72a9d95fc474c37d2b48cd10f7fa9dc"

fetch() {
	local url="$1" file="$2" md5="$3"
	if [ ! -f "$file" ] || ! echo "$md5  $file" | md5sum -c --status; then
		curl -L --fail -C - -o "$file" "$url"
	fi
	echo "$md5  $file" | md5sum -c
}

mkdir -p "$build/zip" "$data/zip"
fetch "$code_url" "$build/zip/T2-RELION-kernel.zip" "$code_md5"
fetch "$data_url" "$data/zip/diff_cal_kernel_data.zip" "$data_md5"
if [ ! -d "$build/src" ]; then
	mkdir "$build/src"
	unzip -q "$build/zip/T2-RELION-kernel.zip" -d "$build/src"
fi
if [ ! -d "$data/data" ]; then
	mkdir "$data/data"
	unzip -q "$data/zip/diff_cal_kernel_data.zip" -d "$data/data"
fi

# shellcheck disable=SC2086
cmake -S "$build/src/T2-RELION-kernel-main" -B "$build/build" \
	-DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_CUDA_ARCHITECTURES="${CUDA_ARCHITECTURES:-native}" ${CMAKE_ARGS:-}
cmake --build "$build/build" -j "${JOBS:-4}"

name="$(nvidia-smi --query-gpu=name --format=csv,noheader | head -n 1)"
slug="$(printf '%s' "$name" | tr -c 'A-Za-z0-9' '-' | sed 's/--*/-/g; s/^-//; s/-$//')"
csv="$build/$slug.csv"
"$build/build/test_coarse" -i "$data/data/diff_cal_kernel_data" -o "$csv" \
	-d "${T2_SAMPLES:-20}" -t "${T2_TIMES:-20}" > "$build/$slug.log" 2>&1

# Columns: name (iteration_sample), translations, orientations, image
# size, RELION's time, then per variant its description, time and error.
awk -F, '
function median(values, count,    i, j, t) {
	for (i = 2; i <= count; ++i) {
		t = values[i]
		for (j = i - 1; j >= 1 && values[j] > t; --j) values[j + 1] = values[j]
		values[j + 1] = t
	}
	return values[int((count + 1) / 2)]
}
NR == 1 { next }
{
	split($1, id, "_")
	it = id[1] + 0
	if (it > last) last = it
	n[it]++
	shifts[it] = $2; transforms[it] = $3; size[it] = $4
	time[it, n[it]] = $5
	for (v = 1; v <= 5; ++v) speedup[it, v, n[it]] = $5 / $(7 + v * 3)
}
END {
	print "| Iteration | Shifts | Transforms | Samples | RELION us | CUDA cores | Tensor cores | + conflict removal | + fetch masking | + data reuse |"
	print "|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|"
	for (it = 1; it <= last; ++it) {
		if (!n[it]) continue
		for (i = 1; i <= n[it]; ++i) values[i] = time[it, i]
		line = sprintf("| %d | %d | %d | %d | %.0f |", it, shifts[it], transforms[it], size[it], median(values, n[it]))
		for (v = 1; v <= 5; ++v) {
			for (i = 1; i <= n[it]; ++i) values[i] = speedup[it, v, i]
			line = line sprintf(" %.2f |", median(values, n[it]))
		}
		print line
	}
}' "$csv"
echo "The CSV: $csv" >&2
