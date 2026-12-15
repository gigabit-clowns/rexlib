# A8 WP1: the insertion spike

Not library code, and not for merging. It measures how `insert_slices`
could run on CUDA, to decide whether the library's insertion is
deterministic (the same bits on every run) or uses atomics.

## Running it

Needs only the CUDA toolkit (12 or 13), CMake 3.24 or later, a C++17
host compiler that the toolkit accepts, `nvidia-smi` and this checkout. It
reads the library's header-only point forms from `../../include` and builds
nothing else of the library.

```sh
cd spikes/a8-insertion
./run.sh --quick   # about a minute: does the machine work?
./run.sh           # the full sweep: under an hour on an RTX A500
```

Then send back the file it names at the end,
`results/<gpu>-<date>.md`. It holds everything: the machine, the
correctness check, the sanitizer, the tables and the raw CSV.

If `nvcc` is not on `PATH`:

```sh
CMAKE_ARGS="-DCMAKE_CUDA_COMPILER=/usr/local/cuda/bin/nvcc" ./run.sh
```

On a machine with several GPUs, choose one with `CUDA_VISIBLE_DEVICES`.
`CUDA_ARCHITECTURES` overrides `native` (for example `80` or `90`), and
`BUILD_DIR` the build directory.

## What it computes

The contract of `include/rexlib/em/ops/reconstruction/insert_slices_operation.hpp`,
in two stages, as the library's CPU does:

1. **Prepared slices (P).** Per transform, its images and shifts are
   summed into one slice with the phase, the weight and the radial weight
   folded in, in a fixed order (the CPU's `summed_slice`).
2. **Insertion.** Every full-spectrum sample of every prepared slice (an
   element with k_x > 0 also stands for -k) is spread by the gridding window
   around K = (N / n) A2ᵀ k; the voxel phase exp(-2πi g·C/N) is applied per
   voxel; the stored half and its ±N/2 aliases follow `find_stored_voxel`.

The variants all read the same prepared slices:

| | Scheme | Same bits twice |
|---|---|---|
| S0 | Floor: reads the prepared slices and computes K, writes nothing per voxel | — |
| S1 | RELION's scatter: a thread per sample, `atomicAdd` of re, im and weight on every voxel of the window | No |
| S2 | xmipp's gather: per slice, a thread per column of the slice's slab along its dominant axis, one `atomicAdd` per voxel per slice | No |
| S3 | Owner tiles: a block per tile of the volume culls the slices in order and gathers them into voxels held in registers, one write per voxel | Yes |
| S3c | Owner tiles with xmipp's column inside the tile: the tile in shared memory, a barrier between slices | Yes |

S3 and S3c also run at a few tile and block shapes (`S3/16^3/256` is a
16³ tile and 256 threads); plain `S3` is 8³ and 256 threads, plain `S3c` 8³
and 128.

## What it reports

- **ns per inserted sample**: the median and the best of the timed
  rounds, CUDA events around the insertion only. A sample is one
  full-spectrum frequency of one slice. Clocks follow temperature, on a
  laptop above all, so: the GPU is first loaded for 20 s; in each case
  every variant runs once untimed; then 5 rounds interleave the variants,
  each round starting one variant later; a variant whose run exceeds 20 s
  is timed 3 times instead of 5.
- **w**: the worst timed round over the best, when above 1.05.
- **d**: voxels whose bits differ between two runs.
- **e**: the largest error against S3 in the same precision, in units of
  ε·Σ|v| (ε the unit roundoff, Σ|v| summed over the terms of the voxel).
- The **check** compares every variant with a CPU reference in double
  (the contract's literal sum) at small sizes, odd and even, every window.
- Cases that do not fit the card's free memory are reported as skipped.

## Files

- `src/common.cuh`: the gather and the geometry that S2, S3 and S3c
  share, through the library's `box_window`, `triangle_window`,
  `kaiser_bessel_window`, `get_slice_shell` and `find_stored_voxel`.
- `src/s1_scatter.cu`, `src/s2_columns.cu`, `src/s3_tiles.cu`: the variants;
  `src/prepare.cu`: stage P; `src/s0_floor.cu`: the floor.
- `src/reference.cu`: the CPU reference. `src/inputs.cu`: inputs drawn
  from a fixed seed, the same on every machine.
- `src/main.cu`: the driver (`a8_spike info | check | sweep | sanitize`).
- `results/`: runs sent back.
