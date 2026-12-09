#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
#
# A0 spike. Compiles one bare experiment with a given toolkit.
# usage: build.sh <toolkit root> <source.cu> <output> [nvcc flags...]
set -eu
toolkit=$1; source=$2; output=$3; shift 3
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../../../.." && pwd)
exec "$toolkit/bin/nvcc" \
	-ccbin "${SPIKE_HOST_COMPILER:-g++-12}" \
	-I "$root/include" -I "$root/src" -I "$root/src/backends/cpu" \
	-I "$root/third_party/half/include" \
	"$@" "$source" -o "$output"
