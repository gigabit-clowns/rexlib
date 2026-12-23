# Backlog

Operations the library lacks, work on its backends and work on the
examples, decided on and waiting to be scheduled. Each operation is a pull
request of its own, as [plugins](docs/agents/plugins.md) says, sized as
[operations](docs/agents/operations.md) says. The names of new operations
are proposals: the pull request that adds one settles its name.

The binding has a backlog of its own, [python/BACKLOG.md](python/BACKLOG.md).

The entries come from the two programs in `examples/python/`,
[reconstruct](examples/python/reconstruct/) and
[expectation_maximization](examples/python/expectation_maximization/): from
what they still compute with NumPy, and from what a refinement built on
them would compute for every batch or every iteration.

## 1. The rest of the alignment operations

What the operations of an expectation step still lack.

- `sort(x, axis)` and `argsort(x, axis)`. Increasing, stable, in the order
  of `top_k`: NaN after every number, and the smaller index first among
  equal elements. Any type but complex. `argsort` returns int64. They are
  what `top_k` selects from, for the case where k is near the extent.
- `em::resize_half_spectrum_3d(spectrum, extent)`. The copy rule of
  `resize_half_spectrum_2d` for the half spectrum of a volume: an element
  is the input element of the same signed frequency, or 0. Not scaled.
- `em::match_slices` and `em::match_weighted_slices`. `match_ctf_slices`
  without a CTF, and with a real image of core (n, n/2+1) in its place:
  the CTF of a dose-weighted tilt, an aberration, a CTF that is already in
  the image. The same pair for the sums per shell,
  `em::correlate_slices` and `em::correlate_weighted_slices`. They mirror
  `insert_slices` and `insert_weighted_slices`. The CPU skeleton of the
  matching already takes what stands for the CTF as a policy. Entry 11
  is about the names of the matching operations.

## 2. `abs2`

    abs2(x) = abs(x)^2

per element. The result is real: for a complex `x` it has the real type of
its precision, and for any other the type of `x`. It replaces
`square(abs(x))`, which takes a square root to square it again and holds
an array in between. The name is the one Eigen and Julia use.

## 3. The power of a half spectrum per shell

    em::half_spectrum_radial_power_2d(spectrum)
    em::half_spectrum_radial_power_3d(spectrum)

The mean of `abs2` over each frequency shell of the full spectrum: the
same as `half_spectrum_radial_average_2d(abs2(spectrum))`, with its shells
and its count of the frequencies. `spectrum` is complex, the result real.

The expectation-maximization example computes it in three places:
`add_powers` and `add_residual`, for every batch of particles, and
`measure_signal`, for the padded reference.

## 4. Fourier shell correlation

    em::half_spectrum_radial_cross_power_2d(a, b)
    em::half_spectrum_radial_cross_power_3d(a, b)
    em::half_spectrum_radial_correlation_2d(a, b)
    em::half_spectrum_radial_correlation_3d(a, b)

`a` and `b` are half spectra of the same extent, and their batch axes
broadcast. The results are real, with the core axis (N/2+1).

- The cross power of a shell is the mean of `Re(conj(a) b)` over the shell
  of the full spectrum. `half_spectrum_radial_cross_power(x, x)` equals
  `half_spectrum_radial_power(x)`.
- The correlation of a shell is its cross power over the square root of
  the product of the two powers, and 0 where either power is 0. In 3D it
  is the Fourier shell correlation, in 2D the Fourier ring correlation.

The correlation reads both operands once and adds its three sums of a
shell in double. It is the fused operation, and the power of entry 3 and
the cross power are what it is made of. The cross power over the power
is also the scale of one map against another.

A refinement computes the correlation of its two half-maps in every
iteration, and makes the signal spectrum of the next one from it. The
expectation-maximization example has no half-maps yet (entry 10), and
takes the signal spectrum from the power of the reference.

## 5. The size of the shells

    em::half_spectrum_radial_count_2d(extent, data_type, affinity)
    em::half_spectrum_radial_count_3d(extent, data_type, affinity)

The number of frequencies of the full spectrum in each shell, as the
radial averages count them. The result has the shape (extent/2+1). A
radial average times it is the sum over the shell.

It replaces `count_frequencies` of the expectation-maximization example,
which repeats in NumPy the shells and the count of
`half_spectrum_radial_average_2d` to turn a mean per shell into a sum and
a sum back into a mean. The operation keeps that definition in one place.

Its documentation says where the sums of `correlate_ctf_slices` cover
fewer frequencies: that operation leaves out the Nyquist frequencies of an
even extent, and the radial averages count them.

## 6. A complex array by a real one

`multiply` and `divide` admit a complex operand with a real one of the
same precision, and give a complex result. Today both operands have one
type. It is a wider type rule for the two operations, not a new one.

`finish`, in both examples, divides the real and the imaginary part of the
numerator one after the other because of it. A filter, a CTF image or a
mask applied to a spectrum is the same product: `radial_half_spectrum_3d`
and `ctf_2d` give real arrays.

## 7. `add_along_axis`

    add_along_axis(x, indices, values, axis)

The scatter that mirrors `take_along_axis`. The result is `x` with every
element of `values` added at the position its index names along the axis:

    result[..., indices[..., j, ...], ...] += values[..., j, ...]

`x` and the result have an extent of their own along the axis, `indices`
and `values` share theirs, and the other axes broadcast. `indices` is
int64 and follows the rule of `take_along_axis`. Elements that share an
index are added in the order of their positions, so the bits do not depend
on the threads. The result may be `x` itself.

It adds values by a key: per group of particles, per optics group, per
class, per viewing direction. `add_by_group` of the
expectation-maximization example does it with `np.add.at`, on two values
per particle that stay on the device until the last batch is done.

## 8. Elementary functions in vector form

The CPU backend calls the C library once per element wherever it needs
`exp`, `log`, `sin`, `cos`, `tan` or one of their relatives. Without
`-ffast-math`, which the build does not use, the compiler has no vector
variant to call, and the loop around the call is not vectorized. The
pattern recurs:

- the elementwise programs of `programs/power/` and
  `programs/trigonometric/`: `exp`, `log`, `sin`, `cos`, `tan`, `sincos`,
  `power`, the hyperbolic and the inverse functions;
- `logsumexp` and `softmax`: one and two `exp` per element of a table of
  scores;
- the phases of a shift: a `cos` and a `sin` per sample of a table,
  through `fill_axis_phase` for every shift of a matching and an
  insertion, and `portable::half_spectrum_translation` for a translation;
- the CTF: `evaluate_sine_run` splits its loop so that the phase is
  vectorized around a `sin` per sample;
- the normal random numbers: a `log`, a `cos` and a `sin` per pair.

What is added is one place in `numerical/` of the CPU backend that
evaluates such a function over a run of float32 or float64 elements in
vector form, which all of the above call.

- The result of an element depends on its value alone: not on its
  position in the run, the length of the run, the strides or the threads.
  The end of a run is loaded into a partial vector, with `LoadN`, and goes
  through the same code as the rest of it.
- Highway evaluates the functions, with `hwy/contrib/math`; none is
  written here. It is the programming library
  [backend layout](docs/agents/backend-layout.md) names: the code is
  compiled once per target, and the target is resolved once, when the
  program is built. It joins the dependencies as
  [dependencies](docs/agents/dependencies.md) says, at its release 1.4.0,
  with `REXLIB_USE_SYSTEM_HIGHWAY`.
- Release 1.4.0 has, for float32 and float64: `exp`, `exp2`, `expm1`,
  `log`, `log2`, `log10`, `log1p`, `sin`, `cos`, `sincos`, `sinh`, `tanh`,
  `asin`, `acos`, `atan`, `atan2`, `asinh`, `acosh`, `atanh` and `hypot`.
  `tan`, `pow`, `cbrt` and `cosh` are in Highway's master and not in a
  release; they move over with the release that has them.
- Highway states the largest error of each function in units in the last
  place: 1 for `exp` and `sincos`; 2 for `exp2`, `log2`, `log10`,
  `log1p`, `asin` and `acos`; 3 for `sin`, `cos`, `atan`, `asinh`,
  `acosh` and `atanh`; 4 for `log`, `expm1`, `sinh`, `tanh` and `hypot`.
  `atan2` has none. Each is tested against those bounds over the arguments
  the callers reach: the phase of a CTF is hundreds of radians.
- Highway also states a valid range for each, such as [-39000, +39000]
  for `sin`, `cos` and `sincos`, and [0, +max] for `log1p`. An argument
  outside it, an infinity or a NaN gives what the C library gives for it.
  Which code an element goes through depends on its value alone.
- A function Highway lacks keeps its call per element, and so do float16
  and the complex types.
- The bits may differ between targets, as between one with FMA and one
  without. On one machine they do not.
- Highway asks for C++17. Its per-target sources are the second exception
  to C++14 that [building](docs/agents/building.md) lists, after
  `parse_device_index`.
- Eigen, already a dependency, is not used for this. Its functions on
  vectors are internal, its width is fixed when it is compiled, and the
  end of a run goes through the C library. Nor is SLEEF, which has every
  function within 1 ULP but is a second library beside Highway.
- The bits of every operation that moves over change once.

## 10. Half-maps in the expectation-maximization example

A map aligned to a reference holds some of that reference, and a
comparison of the two cannot tell that part from signal. The example
aligns all its particles to one reference and takes the signal spectrum
from the power of that reference, so nothing in a run measures what the
particles alone support. Two halves that never see each other's reference
do. What changes, as RELION does it:

- **Two halves.** The particles are split by `rlnRandomSubset`, assigned
  at random when the file lacks it. Each half has its own reference, its
  own sums, its own map and its own model. A particle is never compared
  with the reference of the other half.
- **The measure of an iteration** is the correlation of the two half-maps
  per shell (entry 4), and its resolution the shell where that falls
  below a threshold.
- **The signal spectrum comes from that correlation**, in place of the
  power of the reference. With the correlation of a shell kept within
  0.001 and 0.999:

      signal = tau2_fudge FSC / (1 - FSC) / mean of the denominator

  the mean being that of the denominator of the division over the shell.
  `FSC / (1 - FSC)` times the fudge is the data-versus-prior the model
  file reports.
- **The halves are joined below a resolution**, as an option: at the low
  shells the numerator and the denominator of each half become the mean
  of the two, before the division, so that the halves do not drift apart
  in orientation. RELION's `--low_resol_join_halves`. Those shells are
  then not independent, and the correlation says nothing there.

It needs entry 4. `--subset` already selects one half of a file. How the
two halves are run and named on the command line is left to the plan of
the task.

## 11. The cost model in the names of the matching operations

`match_ctf_slices` scores a hypothesis by one cost model: the logarithm
of the likelihood of the image under Gaussian noise with a variance per
shell, the score of a maximum-likelihood refinement. Its name says only
that it matches. An operation takes no mode flag, as
[operations](docs/agents/operations.md) says, so a second cost model is a
second operation, and the two names have to tell them apart.

    em::match_ctf_slices       ->  em::match_ctf_slices_likelihood
    em::match_slices           ->  em::match_slices_likelihood
    em::match_weighted_slices  ->  em::match_weighted_slices_likelihood

The last two are those of entry 1. The function, the operation class,
the Python wrapper, the CPU program, the tests and the benchmark cases of
each take the new name.

- **Written in full.** `ml` reads as machine learning, and maximum
  likelihood is the estimate a refinement makes from these scores, not
  what the operation computes.
- **The operands keep their names.** `log_prior` and `log_posterior`
  already belong to this cost model.
- **The correlations keep theirs.** The sums per shell of
  `correlate_ctf_slices` belong to no cost model. This score is
  `2 cross - power`, and a correlation coefficient is the cross over the
  square root of the power times the power of the image.
- **The CPU skeleton keeps `slice_matching`.** It compares images with
  slices and takes what a comparison adds as a policy. The policy of this
  score, `slice_score_statistic` with `slice_score_tally`, takes the name
  of the cost model.

No second cost model is decided here. The ones in use elsewhere are the
cross-correlation and its normalized coefficient, in projection matching,
in template matching and in the first iteration of RELION
(`--firstiter_cc`).

## 12. Vector loads in the CUDA reductions

A thread of the CUDA reduction kernel loads one element at a time, so a
reduction of elements of one or two bytes is bound by the instructions it
spends per element, not by the memory: on an RTX A500 a sum of 2^24
contiguous elements takes about 0.56 ms whatever their width, about 30 G
elements a second, which is 89 GB/s in float32 and int32 but 56 GB/s in
float16 and 30 GB/s in int8, against a copy's 77 GB/s.

Where the innermost reduced axis of an input is contiguous and the chunk
of a row is aligned, a row can load 16 bytes at a time and lift each
element of the vector, folding them in their order. What it changes:

- `loops/reduction_launch.hpp`: a load of a vector of elements, and a row
  that steps by a vector, with the elements before the first aligned one
  and after the last folded one by one;
- `skeletons/reduction/reduction_plan.cpp`: whether the pass may load
  vectors, from the strides and the offsets of the inputs and the size of
  their elements, and a chunk size that is a whole number of vectors;
- the order of the fold within a row, which the tolerance of a sum
  already covers, being that of any order.

The measure is GB/s on the four shapes of the A5 benchmark, `[2^22, 4]`
along either axis and 2^24 contiguous and strided, in float16, int8 and
int16, against the copy; float32 and float64 must not lose.

## 13. Few lines and double precision in the CUDA scan

Two shapes of `cumulative_sum` on CUDA run far below a copy on an RTX
A500, whose copy runs at 89 GB/s.

**Few lines whose elements lie apart.** `[2^22, 4]` along axis 0, four
lines of 2^22 next to each other in memory, runs at 10.6 GB/s. The scan of
each chunk goes lanes first with one thread per line, so a block of 256
threads holds four that work. When the lines are fewer than a block
holds, the threads of a block can also spread over consecutive chunks of
those lines, each scanning one chunk of one line in order, the chunks
being those of the reduction pass. The cut still depends on the extents
alone. What it changes:

- `skeletons/scan/scan_plan.cpp`: the lanes of the scan of each chunk, as
  many as the lines rounded up to a power of two, and the chunks a block
  takes;
- `loops/scan_launch.hpp`: a thread's line and chunk from its lane and
  its place among the chunks of the block.

**Double precision.** A long line of float64 runs at 42 GB/s, where
`cub::DeviceScan` with `run_to_run` runs at 68 GB/s on 2^24 elements; in
float32 the scan runs at 59 GB/s and `DeviceScan` at 54. The A500 adds in
double precision at a fraction of the rate of single, and a tile of the
scan adds about five times per element in `cub::WarpScan`, besides the
chunk reduction. A thread can fold several consecutive elements in order
first and scan their accumulators across the tile, which the tolerance
covers, being that of any order of the elements up to each.

The measure is GB/s on `[2^22, 4]` along either axis, `[4, 2^22]` along
1, `[4096, 4096]` along either axis and 2^24, in float32 and float64,
against the copy and `DeviceScan`.

## 14. Adversarial orders, large k and strided lines in the CUDA selection

Three cases of `top_k` on CUDA run far below a copy on an RTX A500, whose
copy runs at 89 GB/s; random float32 lines of 2^24 read at 80, 73 and
33 GB/s at k = 1, 64 and 1024.

**Ascending lines.** Every element ranks before the worst kept, so the
block regime merges whenever the entries of a block fill, every 1024
elements or so: one line of
2^24 float32 reads at 5.2, 5.1 and 1.2 GB/s at k = 1, 64 and 1024.

**More kept than a block holds.** Past
`REXLIB_CUDA_TOP_SELECTION_MAX_KEPT` the plan sorts every element with
`cub::DeviceMergeSort`: 0.3 to 0.6 GB/s at k = 4096, whatever the shape
or the order of the data.

Both have one remedy, a radix select, as AIR top-k and PyTorch do: a
histogram of the digits of an order-preserving key of each element, best
digit first, fixes the k-th element in a few reads of the line whatever
the order of the data, and a pass in order of position then keeps the
elements before it and, among those equal to it, the first. The kept
elements are then sorted by the selection's order, which is exact as any
sort by a total order is. What it adds:

- an order-preserving key for each admitted type and order, with the
  NaNs as one class above every number and ±0 as one;
- a regime in `skeletons/top_selection/top_selection_plan.cpp`, its
  histogram, digit-choice and compaction passes in
  `loops/top_selection_launch.hpp`, and its scratch.

**Lines that lie closer than their axis.** 10^5 float32 lines of 1000
along an outer axis, each element 400 KB after the one before, read at
3.6 GB/s at k = 1 and 64: the lines outnumber the partitions a wave runs,
so each takes one block, whose threads read elements of one line far
apart.
Threads can take consecutive lines instead, as the lanes of the scan do,
each keeping its own candidates.

The measure is GB/s on 1 × 2^24, 1000 × 10^5 and 4 × 2^22 along the
inner axis and 10^5 × 1000 along the outer one, at k = 1, 64, 1024 and
4096, on random, ascending and tied float32 and float64, against the copy;
the random cases must not lose.

## 15. Small arrays and shifted inner axes in the CUDA roll

`fftshift` and `ifftshift` on CUDA copy the `2^k` blocks of a shift of `k`
axes one launch after the other (see
[CUDA conventions](docs/agents/cuda-conventions.md)). Two cases run below a
copy of the same float32 array on an RTX A500, timed from the host:

**Small arrays.** Each block costs a launch: about 6 µs more per block
than a copy. A 64 × 64 image takes 24.5 µs shifted on both axes, 12.7 µs
on one and 11.8 µs to copy; a 16³ volume takes 20.9 µs on its three axes,
against 4.8 µs.

**A shifted inner axis.** A block holds part of each row, so the copy of
a contiguous array walks its blocks by the strided path: 4096² reads at
79 GB/s shifted on both axes or the last, and at 89 shifted on the first
only, against a copy's 90; 256³ on all three axes at 70.

One launch over every block, each thread finding its block from the
prefix of the blocks' element counts, removes the extra launches and
keeps any number of axes. A gather that walks whole rows of the output and
wraps the position along the shifted axes keeps the dense path as well,
at the cost of kernels of its own. What it changes:

- `skeletons/roll/`: the plan of the one launch, and its program;
- `loops/`: the walk over several layouts in one launch, or the gather.

The measure is time per call on 64² and 16³ along their shifted axes,
and GB/s on 4096², 256 × 128² along its last two axes and 256³, against
the copy; the large arrays must not lose.

## 16. Half precision, more axes and the scale pass in the CUDA Fourier transforms

`fft`, `ifft`, `rfft` and `irfft` on CUDA run cuFFT through
`skeletons/fourier/` (see [CUDA conventions](docs/agents/cuda-conventions.md)).
Three things are left out, and are each worth a pull request once a caller
needs them:

**The scale pass.** A normalization other than the identity costs a pass
of its own over the output, unless the output is staged, where it is
fused into the copy out, or the input is a half spectrum, whose staging
copy carries it: `irfft` never pays one. On an RTX A500, timed from the
host, a float32 `ifft` of 1024 rows of 4096 points takes 1482 µs against
the transform's 747, and of 1024² 572 µs against 384; a transform of the
same plan straight through cuFFT takes what `fft` takes, within noise. Two
ways out: fuse the scale into the copy in when the input is staged, which
costs nothing new; and cuFFT's callbacks for the rest, whose legacy form
needs the static library and whose LTO form needs nvJitLink at run time
and a driver that takes the toolkit's PTX, which driver 535 does not for
12.9.

**More than three axes.** A transform along four or more named axes is
unsupported. One along three of them and then along the rest, as two
plans in stream order, is the decomposition the first package left out
on purpose.

**Half precision.** cuFFT transforms float16 through `cufftXt` for powers
of two only and on sm_75 and newer; the CPU does not transform it at all.

What it changes: `skeletons/fourier/` (the plan and the program) and
`libraries/cufft/fft/`. The measure is time per call of `ifft` on 1024²,
2048² and 1024 × 4096 along its rows, float32 and float64, against `fft`
of the same array.

## 17. Small cores and 32 bit indices in the CUDA matrix products

`matmul`, `matvec` and `vecmat` on CUDA are contractions over the
reduction skeleton (see [CUDA conventions](docs/agents/cuda-conventions.md)):
right for every shape, but below a copy on stacks of small cores. On an
RTX A500 with CUDA 12.9, over 10^6 cores of 2x2 to 4x4 matrices and 2D to
4D vectors, contiguous, broadcast, transposed and with the stack
innermost (32 cases a type), as a share of a copy's bandwidth, worst and
median:

| Type | Contraction (shipped) | Thread per output | Thread per stack element |
|---|---|---|---|
| float32 | 29 / 45 | 34 / 96 | 48 / 100 |
| float64 | 34 / 77 | 34 / 98 | 58 / 100 |
| complex64 | 35 / 81 | 35 / 101 | 31 / 97 |
| int32 | 27 / 42 | 34 / 78 | 46 / 98 |

The two kernels of the spike lose in different places: a thread per output
element where the stack axis is innermost, a thread per stack element,
holding its matrices in registers, on wide 3x3 and 4x4 products. The
better of the two at each shape reaches 70 % (float32), 98 % (float64),
96 % (complex64) and 61 % (int32) at worst. Either is a regime beside the
contraction, chosen by the extents of the cores, never a replacement: a
long contracted axis with few outputs runs 360 to 400 times slower in a
thread per output than in the contraction, and a thread per stack element
holds no large core.

The thread per output reached those figures only with 32 bit indices and
two divisions per element; with the 64 bit index arithmetic of the strided
kernels it fell to 68 % at 4x4. A 32 bit path in `loops/strided_kernel`,
taken where every offset of a launch fits, may pay for the elementwise
programs too.

What it changes: a kernel in `programs/linalg/`, the choice in the
builder, and its own cases at the boundary of the extents. The measure is
the table above with the shipped programs, against the copy.

## 18. Large matrix products on CUDA through cuBLAS

`matmul` on CUDA contracts each output element in a reduction over its
row and column, which reads its operands from cache at every element and
uses no tiles. That serves small cores, the use so far, but not large
products. On an RTX A500 with CUDA 12.9, a single square product against
`cublas<t>gemmStridedBatched`: from 256² up, cuBLAS is 17 to 25 times
faster in float32 and 1.3 to 3 times in float64. On the small cores it
reaches 3 to 29 % of a copy, below the contraction, and it takes neither
integers, nor a broadcast inside a stack, nor a stack whose stride is not
uniform.

So it is a regime beside the contraction, for float32, float64 and the
complex types where every core is large and each operand has a unit
stride along one of its core axes and one stride over its stack, and
when large products are needed. What it changes: `libraries/cublas/` (a
handle per device and stream, as `libraries/cufft/` holds plans), the
choice in the product's builder, the link to cuBLAS in the plugin and in
its wheel, and cases at the boundary of the regime. The measure is time
per product at 128² to 2048² and over stacks of 64², float32 and
float64, against the contraction and against cuBLAS called directly.

## 19. `standardize_background` on CUDA

`standardize_background` has no CUDA program. Its use is particle
extraction, which is bound by reading and writing images, so a program on
the device would save nothing there yet. It becomes worth it when the
extracted particles stay on the device for what follows, or when
extraction runs from data already there.

The shape it would take: the background moments as a portable reducer,
masked by the ball the operation excludes and so taking the position of
each element (the reducer with an index of `argmin` and `argmax`), with
the CPU's bits unchanged; two passes on the CUDA reduce-map skeleton
(`softmax`'s), the second reading the statistics of the first on the
device; then the map, which keeps a standardized value within the bounds
or draws from the standard normal distribution with Philox by key and
counter (`portable/random/`). What it changes: the reduce-map skeleton,
which runs one pass today, and the CPU's moments kernel. The measure is
time per image stack against a copy, and the draws compared exactly.

## 20. Few shifts and images with their own orientations in the CUDA matching of slices

`match_ctf_slices` on CUDA (see
[CUDA conventions](docs/agents/cuda-conventions.md)) is tuned for images
that share many orientations and have many shifts each. Three cases fall
behind it. On an RTX A500 with CUDA 12.9, slices and a volume of 128, the
linear window and complex64, where 8 images against 1024 orientations
they share and 32 shifts take 11.0 ms, 6.1 of them in the product:

- **Few shifts an image.** The tile of the product is the smallest with a
  row for each shift of an image, so 8 shifts or fewer take the tile of 8
  rows by 128 columns, which multiplies half as fast as that of 32 by
  128: 12.6 ms against 6.0 for the product of the case above. Filling
  the rows of 32 by 128 with more images took the product of 8 images
  and 8 shifts from 3.2 to 1.6 ms, and that of 64 images and 4 shifts
  from 12.4 to 5.7. The images of a row group share the list of the
  orientations any of them keeps, so where each keeps different ones the
  larger group multiplies pairs nobody keeps: at one shift, with each
  image keeping its own eighth of the orientations, 1.5 ms against 1.2.
  The host does not know what the scores to add to hold, so the choice is
  by the shapes, images and shifts together, or made on the device.
- **Images with their own orientations.** Each slice is then read by one
  image, and it is written once and read twice, by the power and by the
  product: 8 images with 1024 orientations each and 32 shifts take 51 ms,
  24.7 extracting, 18.2 in the power and 11.1 in the product. The product
  holds the samples of its columns in shared memory already. With the
  weights of an image as one more row it would give the power too, which
  now leaves a sample past the last shell of an image unread, where a
  shared part would multiply it by 0.
- **One orientation an image.** 4096 images with an orientation each and
  8 shifts take 105 ms, 62 of them in the product and 26 in the power,
  for an eighth of the pairs of the case above: every image is a tile of
  its own, 8 rows by one column of 128, in a block per part. A product
  for few columns would split the samples of a part among its threads
  instead of the pairs. The order in which a part is summed would then
  be another one, fixed by the shapes as the tile is, which the bound of
  the differential cases allows.

What it changes: the tile and the row groups of `slice_matching_layout`
for the first, the product and the power kernels of
`slice_matching_launch_table.cu` for the second, and a product of its
own, with its choice in the layout, for the third. The measure is the
time of the product and of the call in the cases above, with scores that
keep every orientation, the same eighth and a different eighth an image,
against the shipped program; the shared case must not lose. The tile
timings above were taken before a thread of the product that owns no sum
to write stopped adding, and are to be taken again.

## 21. Neighbouring orientations in the CUDA extraction of slices

Slices of neighbouring orientations read the same voxels: where the
orientations of a batch lie a few angular steps apart, as those of an
image in a local search, a sample of every slice lands within a few
voxels of the same place. The device finds those voxels in its cache only
if its blocks in flight, which share one, read little else in between.
The extraction of `match_ctf_slices` (see
[CUDA conventions](docs/agents/cuda-conventions.md)) launches the slices
fastest, so its blocks in flight are the same samples of consecutive
slices. `extract_slices` runs as a core map, whose blocks each take a run
of slices of their own and so stand at as many places of the volume.

On an RTX A500 with CUDA 12.9, slices of 256 from a volume of 512, the
linear window and complex64, 5 images with 205 orientations each and 32
shifts, the orientations of an image being one at random turned by
rotation vectors of up to 3 steps an axis, a step moving the Nyquist
frequency by a pixel:

- `match_ctf_slices` takes 19.5 ms, and 71.5 with every orientation at
  random. Its extraction takes 0.44 ns a sample against 2.5.
- Wider neighbourhoods lose it gradually: 24, 26, 29, 36 and 48 ms at
  1.5, 3, 6, 12 and 24 steps, against 76 at random in that session.
- `extract_slices` takes 49 ms for the same 1025 slices and 56 at random:
  four times the extraction of the matching for the first.
- A volume of 128 shows no difference in either.

Three things are open:

- **`extract_slices` does not gain.** No caller extracts slices of
  neighbouring orientations today, the searches going through the
  matching, so this waits for one.
- **Orientations in no order pay for it in the matching.** In a patched
  copy of the A8 matching spike, a block a slice and 256 samples, the
  extraction took 2.3 to 2.4 ns a sample with the slices fastest against
  1.8 to 2.2 with the samples fastest. A block of several slices by fewer
  samples was not measured.
- **Only the A500 was measured**, whose cache is 1 MB. A card with a
  larger one may hold the voxels of a neighbourhood in either order, and
  a Kaiser-Bessel window reads more voxels a sample.

What it changes: for `extract_slices`, a stage that works out what the
samples of each slice share and a grid as the matching's, in
`slice_extraction_program` and its launch table, or a regime of
`core_map_schedule` whose blocks in flight hold consecutive batch elements
at one span, their maps kept from a stage of their own instead of built
once a block; for the matching, the grid of `launch_extract` in
`slice_matching_launch_table.cu`. The measure is the time of the
extraction in the cases above, with neighbourhoods of 1.5 to 24 steps and
orientations at random, volumes of 128 and 512, on the A500 and on a card
with a larger cache; orientations at random must not lose.

## 22. Sums of each orientation in the CUDA correlation of slices

`correlate_ctf_slices` on CUDA (see
[CUDA conventions](docs/agents/cuda-conventions.md)) is tuned for sums of
each image or class: a unit, whose terms the shells add, is then an image
and all the orientations it is matched against. Where the sums are kept
per orientation, a unit is an image and one orientation, and the units
outnumber the live hypotheses of a sparse search. On an RTX A500 with
CUDA 12.9, slices of 128 from a volume of 256, the linear window and
complex64, 8 images against 1024 orientations they share and 32 shifts:

- **Units without a live hypothesis.** With 6665 hypotheses live, sums
  of each orientation take 15.9 ms against 5.7 for sums of each image.
  The terms take 53 % of the call: a unit without a live column writes
  nothing, but its threads, one a sample, are launched and read its
  count. The scratch of the terms, 16 bytes a unit and sample, also cuts
  the call into runs. A grid over the live units only, compacted as the
  columns of a unit are, would launch for what is live.
- **The walk of the shells.** With 128 orientations and every hypothesis
  live, sums of each orientation take 12.1 ms against 5.1, 42 % of the
  call adding the samples of each unit by shell: a thread a unit and
  shell walks a segment of its own, so the threads of a warp read
  nothing that the others do. A warp a unit, its threads splitting the
  samples of a shell and adding them in a fixed order, would read
  coalesced; the order would then be another one, fixed by the shapes,
  which the bound of the differential cases allows.

What it changes: the terms, segments and fold kernels of
`slice_shell_launch_table.cu`, and the measure of `slice_shell_statistic`
if the terms are kept only for live units. The measure is the time of
the call in the cases above, with sums of each orientation, of each image
and orientation, of each image and one for all, against the shipped
program; the sums of each image must not lose.

## 23. Slices that insert nothing in the CUDA insertion

`insert_slices` and its siblings on CUDA (see
[CUDA conventions](docs/agents/cuda-conventions.md)) run a prepare stage
and a gather, and the prepare stage costs the same whatever a slice adds.
Its grid covers every sample of every slice: a slice whose weights are all
0 is found inactive only once its samples are written, and the shells
after the last radial weight that is not 0 are walked as the others are.
The CPU reads neither.

A search inserts mostly such slices. The expectation-maximization example
inserts a particle at every child of its 64 candidates, and refines about
8 of them. On an RTX A500 with CUDA 12.9, particles of 288 at a
padding of 1.5, 32 to a batch: the insertion takes 2.2 s of the 2.5 s of a
batch, 1.8 of them in `prepare_slices_kernel` and 0.4 in the gather. The
whole example, at a padding of 2, in particles a second:

| Options | CPU, i7-1360P | CUDA |
|---|---|---|
| default | 4.2 | 10.9 |
| `--max-resolution 8` | 29 | 9.2 |
| `--max-resolution 8 -k 16` | 33 | 22 |

Two parts, each of use alone, and neither tried yet:

- **The slices that insert.** The weights are on the device, so a stage
  compacts the slices with one that is not 0 into a list, in their order,
  as the matching compacts its live columns, and the prepare stage and the
  gather take the list. The runs, planned at build from the shapes, would
  hold positions of the list.
- **The shells that insert.** A block stops at the last shell with a
  radial weight, as the matching's do with its samples sorted by shell.

What it changes: the prepare stage and its launch in
`slice_insertion_prepare_launch.hpp`, and the runs of
`slice_insertion_program`. The bits stay as they are, each voxel adding
the same slices in the same order. The measure is the time of the call with
an eighth of the slices weighted and with a third of the shells, against
the shipped program; with every slice and shell weighted it must not lose.

## Not shaped yet

Steps of a refinement that have no contract yet.

- **Symmetry.** A map with point-group symmetry is the sum of the
  insertions at every symmetry mate. The transforms times the matrices of
  the group (`matmul`) give that today, at one insertion per mate and
  particle. An operation that applies the group to the accumulated
  numerator and denominator would cost one pass per mate instead.
- **2D references.** The insertions, the extraction, the matching and the
  correlation take the half spectrum of a volume. 2D classification needs
  the same family over the half spectrum of an image.

## Considered and left out

Steps of the examples that stay as they are, with the reason.

- **`sum(abs2(x))` and `mean(abs2(x))` as operations.** Over a half
  spectrum a plain sum is not the power of the signal: an element with a
  positive frequency along x stands for two frequencies of the full
  spectrum. The power per shell (entry 3) with the size of the shells
  (entry 5) is, and it is what the examples need.
- **Euler angles to matrices and back.** They are converted once at the
  beginning of a run and once at its end, on the host.
- **A fused `finish`.** The regularized division is the combination of
  one caller, runs once per iteration, and entry 6 shortens it.
- **The search grids**: `make_orientations`, `make_shifts`,
  `make_child_rotations`, `make_child_shifts`. They are made once per run,
  hold a few thousand values and are transferred once.
- **`stack`, `concatenate`, `repeat`, `tile`, `meshgrid`, `interp`,
  `searchsorted`, `bincount` and a median.** Only the setup and the
  output of the examples use them, on a few values. `sort` gives the
  median of the scales.
- **Zero padding in real space.** `zeros`, and `copy` into a `subarray`.
- **A mask in real space.** A product with a mask image made once.
- **A sum per shell.** The radial average times entry 5.
- **The arithmetic per shell of the prior**, and the tables of the STAR
  files. A few dozen values, on the host.
