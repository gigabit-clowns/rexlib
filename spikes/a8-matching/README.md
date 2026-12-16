# A8 WP4: the matching spike

Not library code, and not for merging. It measures how
`match_ctf_slices` and `correlate_ctf_slices` could run on CUDA, to choose
the scheme of the score (RELION's fused kernel, a two-stage product on
CUDA cores, or a two-stage product on tensor cores as T2-RELION's), the
precision of its sums, what the extraction costs beside it, and how the
correlation's per-shell sums are reduced in a fixed order.

## Running it

Needs only the CUDA toolkit (12 or 13), CMake 3.24 or later, a C++17
host compiler that the toolkit accepts, `nvidia-smi` and this checkout. It
reads the library's header-only point forms from `../../include` and builds
nothing else of the library.

```sh
cd spikes/a8-matching
./run.sh --quick   # a few minutes: does the machine work?
./run.sh           # the full sweep: twenty minutes on an RTX A500
```

Then send back the file it names at the end,
`results/<gpu>-<date>.md` (with `-2`, `-3` and so on when that day's
report is already there: none is replaced). It holds everything: the
machine, the tensor-core units, the correctness check, the sanitizer, the
tables and the raw CSV.

If `nvcc` is not on `PATH`:

```sh
CMAKE_ARGS="-DCMAKE_CUDA_COMPILER=/usr/local/cuda/bin/nvcc" ./run.sh
```

On a machine with several GPUs, choose one with `CUDA_VISIBLE_DEVICES`.
`CUDA_ARCHITECTURES` overrides `native` (for example `80` or `120`), and
`BUILD_DIR` the build directory.

Two parts are built only where they can be:

- The tensor-core units are inline PTX (`mma.sync`, `ldmatrix`). CMake
  tries each for the architecture; `run.sh` then has each compute a small
  product in a process of its own, and leaves out one that fails.
- The cuBLAS speed mark, if the toolkit ships cuBLAS.

## What it computes

The contracts of
`include/rexlib/em/ops/alignment/match_ctf_slices_operation.hpp` and
`correlate_ctf_slices_operation.hpp`, for one volume in the prepared form
of A7 (the `float2` or `int4` 3D array with guard planes that
`prepare_slice_volume` makes), I images, R transforms and T shifts. K is
the count of scored samples of a slice.

With the CTF on the image side, the score of a hypothesis (i, r, t) is

    2 Re sum_k conj(S_r) Q_i p_t  -  sum_k (m r c_i^2) |S_r|^2

where S_r is the slice of the transform (extracted with a radial weight
of 1), Q_i = m r c_i X_i, and p_t = exp(2 pi i k.s_t / n) is the product
of a factor per axis. The stages:

| | Stage |
|---|---|
| E | The slices of the transforms that some image keeps, packed (R x K), by A7's gather; `coarse` is the one linear fetch of `weight_precision::coarse` |
| Q | Q (I x K), m r c^2 (I x K), and p (T x K) from the two tables of each shift |
| L | Per image, the list of its transforms with a live shift, in order, compacted on the device |
| P | The power terms, (I x K).(K x R): a block per (8 images, 128 transforms) walks K; as **P power K/n**, the samples are split across n blocks, whose parts a second launch adds in order |
| X | The cross terms, the real product (I T x 2K).(2K x R): a variant below |
| F | log_posterior = log_prior + 2 cross - power, the parts of X added in order |

The variants of the score:

| | Scheme | Same bits twice |
|---|---|---|
| M0 | The floor: S and Q read once, a thread per stride of 16 samples, with no product | |
| M1 | RELION's coarse kernel (`diff2.cuh`), fused: a block per (image, 16 live transforms) projects them pass by pass into shared memory, a thread per shift computes its phase and the difference form, and a reduction in a fixed order replaces RELION's `atomicAdd` | Yes |
| M1t | M1 in the product form, the phases read from their table | Yes |
| M2 | Two-stage, CUDA cores: a block owns a tile of (shifts of images) x (live transforms) and walks K in strides of 16 samples; Q p is built from the tables as it is fetched; the sums are in registers | Yes |
| M3 | M2's blocking on tensor cores: `mma.sync m16n8k8` in TF32 fed by `ldmatrix`, as three TF32 products per float product (3xTF32) and as one (TF32) | Yes |
| M3d | complex128 on FP64 tensor cores (`mma.sync m8n8k4`) | Yes |
| cuBLAS | `sgemm` on the materialised operands, with and without TF32: a speed mark only, with no lists and no parts | |

M2 and M3 run at tile shapes (shifts x transforms): 8x128, 32x128, 64x128,
128x64 and 256x64; complex128 at 32x64. Their switches:

- **K/n parts** and **K/n atomicAdd**: the samples split across n blocks
  per tile, the parts left in scratch for stage F, or added with
  `atomicAdd` as T2-RELION does (not the same bits twice). Timed in every
  case whose tiles are fewer than twice the card's multiprocessors, at
  the tile shape the case would take; at the base and at N = 512, the
  parts are timed at every tile shape, plain TF32 included.
- **per n then double**: the sums kept in float for n samples, then moved
  to a double; and **double products**.
- **Q p in scratch**: the rows of a tile read from a materialised
  (I T x K) array instead of built from the tables.
- **own-lists** in the name of a case: each image takes its own list even
  though nothing is masked, as a caller that cannot know must; otherwise a
  case without a mask lets a tile's rows span images.
- **mask=own** in the name of a case: each image has transforms of its
  own, the image i keeping the block i of the R with every shift, so no
  slice is shared between images.

The correlation, on the same stages E, Q and L (with the weights as the
mask):

| | Scheme | Same bits twice |
|---|---|---|
| K1 | RELION's `wavg.cuh`: a block per live (image, transform), a thread per sample, `atomicAdd` into the sums of the samples of the image; the shells after | No |
| K2 | A thread per (image, sample) adds its live transforms in order; the shells after | Yes |
| K3 | A thread per (image, live transform, shell) adds the samples of the shell; the transforms are folded in order: the CPU's order | Yes |

The shells are summed either as segments of a table packed by shell
(`by-shell` in the name of a case), or, for a row-major table, by A7 WP3's
owner walk (a thread per slab of rows and shell).

Unlike the library, the spike holds every slice of a case at once (no runs
under a byte budget) and one volume.

## What it reports

Per case, one row per stage and variant:

- **Median ms, best ms, worst/best** of the timed rounds, CUDA events
  around the launches. The GPU is first loaded for 20 s; in each case
  every variant runs once untimed; then 9 rounds interleave the variants,
  each round starting one variant later; a variant whose run exceeds 2 s
  is timed 3 times, and one above 10 s once. Every timed launch follows
  20 ms of arithmetic on the same stream (`--load ms`; 0 for none): a
  laptop card sets its clocks by its load, and without it the short
  kernels ran up to 3 times slower and spread by as much between cases.
- **ns per unit**: per slice sample for E; per hypothesis sample (a live
  hypothesis times K) for the score: 2 real multiply-adds of the product.
- **Differing**: the elements whose bits differ between two runs.
- **Error (eps)**: in the sweep, the largest difference from the score
  computed in double from the device's own slices and image side, at 4096
  hypotheses, over 1 + the sum of the moduli of the terms (the scale of
  the conformance fixtures), in units of the epsilon of the type. In the
  check, the same against the host reference at every hypothesis.
- The **check** compares every variant with a reference on the host (the
  contracts' sums as written, in double, extraction included) at small
  sizes: odd and even n and N, every window, both types, masks, a radial
  weight of 0, a last shell below n / 2. The reference takes the CTF the
  device evaluated: in float its phase holds hundreds of radians at the
  edge of the spectrum, and the host's would differ by more than the sums
  do.
- Under each case of the matching, **the whole**: E + Q + L + P + X + F for
  each scheme at its fastest shape, split or not, with the fastest P
  (which the line names), the share of E in it, the same with
  the coarse extraction where the case times it, and the fused kernels
  (which need only L and F beside them).
- Cases that do not fit the card's free memory are reported as skipped.

## T2-RELION's artifact

`./t2-artifact.sh` (optional; needs the network, CMake 3.27 and 12 GB)
downloads the paper's kernel artifact and its data from Zenodo, checks
them, builds the artifact unchanged and prints the speedup of each of its
five variants over RELION's kernel, per iteration. Nothing of the artifact
is in this repository.

## Files

- `src/common.cuh`, `src/device.cuh`: the case as kernels receive it, and
  the sample of a slice, through the library's `box_window`,
  `triangle_window`, `kaiser_bessel_window`, `slice_frame`,
  `half_spectrum_translation`, `contrast_transfer_function_2d`,
  `get_slice_shell` and `find_stored_voxel`.
- `src/extract.cu`: stage E. `src/image_side.cu`: stages Q and L, and the
  probe of the error. `src/power.cu`: stages P and F.
- `src/m1_fused.cu`, `src/m2_product.cu`, `src/m3_tensor.cu`,
  `src/m3_double.cu`: the variants; `src/product.cuh`: what the two-stage
  ones share. `src/k_correlate.cu`: K1, K2, K3 and the shells.
- `src/reference.cu`: the host reference. `src/inputs.cu`: inputs drawn
  from a fixed seed, the same on every machine, and the prepared volume.
- `src/main.cu`: the driver
  (`a8_match info | unit | check | sanitize | sweep`).
- `results/`: runs sent back.
