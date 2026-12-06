# Backlog

Operations the library lacks and work on the examples, decided on and
waiting to be scheduled. Each operation is a pull request of its own, as
[plugins](docs/agents/plugins.md) says, sized as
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
  matching already takes what stands for the CTF as a policy.

## 2. `abs2`

    abs2(x) = abs(x)^2

per element. The result is real: for a complex `x` it has the real type of
its precision, and for any other the type of `x`. It replaces
`square(abs(x))`, which takes a square root to square it again and holds
an array in between. The name is the one Eigen and Julia use.

## 3. `sum_abs2` and `mean_abs2`

    sum_abs2(x, axes, keep_dimensions)  = sum(abs2(x), axes, keep_dimensions)
    mean_abs2(x, axes, keep_dimensions) = mean(abs2(x), axes, keep_dimensions)

Reductions, with the shape rule of `sum`. The result has the type `abs2`
gives, and for `mean_abs2` the type `mean` makes of it. They read `x` once
and hold nothing in between. On the CPU they are element kernels of the
reduction skeleton, as `logsumexp` is.

Over a half spectrum they are not the power of the signal: an element with
a positive frequency along x stands for two frequencies of the full
spectrum. Entry 4 times entry 6 is.

## 4. The power of a half spectrum per shell

    em::half_spectrum_radial_power_2d(spectrum)
    em::half_spectrum_radial_power_3d(spectrum)

The mean of `abs2` over each frequency shell of the full spectrum: the
same as `half_spectrum_radial_average_2d(abs2(spectrum))`, with its shells
and its count of the frequencies. `spectrum` is complex, the result real.

The expectation-maximization example computes it in three places:
`estimate_noise` and `measure_residual`, for every batch of particles, and
`measure_signal`, for the padded reference.

## 5. Fourier shell correlation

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
shell in double. It is the fused operation, and the power of entry 4 and
the cross power are what it is made of. The cross power over the power
is also the scale of one map against another.

A refinement computes the correlation of its two half-maps in every
iteration, and makes the signal spectrum of the next one from it. The
expectation-maximization example has no half-maps yet, and takes the
signal spectrum from the power of the reference.

## 6. The size of the shells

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

## 7. A complex array by a real one

`multiply` and `divide` admit a complex operand with a real one of the
same precision, and give a complex result. Today both operands have one
type. It is a wider type rule for the two operations, not a new one.

`finish`, in both examples, divides the real and the imaginary part of the
numerator one after the other because of it. A filter, a CTF image or a
mask applied to a spectrum is the same product: `radial_half_spectrum_3d`
and `ctf_2d` give real arrays.

## 8. `add_along_axis`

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
class, per viewing direction. `add_scale_sums` of the
expectation-maximization example does it with `np.add.at`, after bringing
two values per particle to the host for every batch.

## 9. Euler angles

    em::euler_to_matrix(angles)
    em::matrix_to_euler(matrices)

`angles` has the core axis (3): rot, tilt and psi, the ZYZ angles of
RELION, in radians. `matrices` has the core axes (3, 3), the rotation
that the `transform` operand of the slice operations holds in its first
three columns. Where the tilt is 0 or pi, `matrix_to_euler` gives a rot
of 0.

Both examples carry a copy of `euler_matrices`, and the
expectation-maximization example the inverse too, in NumPy. A sign in
either is the kind of mistake that a program finds late.

## 10. The examples on any device

Both examples run only on a device whose memory is the host's. They pass
`rexlib.from_dlpack` of a NumPy array straight to an operation and read a
result with `np.asarray`, and no transfer is written between the two. On
a CUDA device neither holds. What changes, in `reconstruct.py` and in
`expectation_maximization.py`:

- **A device option.** `-d`, `--device`, with `cpu` as its default, in
  place of the literal `rexlib.device("cpu")`.
- **Transfers are written.** What the host makes goes through
  `rexlib.to_device` before an operation takes it: the images, the
  transforms, the CTF parameters, the weights of the shells, the search
  grids, the reference. What the host reads goes through `rexlib.to_host`
  before `np.asarray`: the poses, the sums per shell, the map.
- **Host data is written into memory of the device.** An array the host
  fills is made under the device with `rexlib.empty` and
  `rexlib.hardware.MemoryResourceAffinity.host`, filled through its
  buffer, and given to `to_device`. Where the device shares the memory of
  the host, as the CPU does, that is an alias and nothing is copied.
  Elsewhere it is the memory the device copies from fastest. For the
  images it means vitrio reads into such arrays: its `DataLoader` takes
  an `allocator` and its `read` an `out`.
- **Accumulators and constants are made on the device**, with
  `rexlib.zeros`, `rexlib.full` and `rexlib.arange`, not as NumPy arrays:
  the numerator and the denominator, the priors of the matching, the sums
  of `correlate_ctf_slices`, the constants of `scalar`.
- **Nothing comes back to the host inside the loop over the batches.**
  The sums of a run stay on the device (entries 6 and 8), and the poses
  of the batches are read after the loop.

Entries 3 and 4 of [python/BACKLOG.md](python/BACKLOG.md) are part of it.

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

- **A fused `finish`.** The regularized division is the combination of
  one caller, runs once per iteration, and entry 7 shortens it.
- **The search grids**: `make_orientations`, `make_shifts`,
  `make_child_rotations`, `make_child_shifts`. They are made once per run,
  hold a few thousand values and are transferred once.
- **`stack`, `concatenate`, `repeat`, `tile`, `meshgrid`, `interp`,
  `searchsorted`, `bincount` and a median.** Only the setup and the
  output of the examples use them, on a few values. `sort` gives the
  median of the scales.
- **Zero padding in real space.** `zeros`, and `copy` into a `subarray`.
- **A mask in real space.** A product with a mask image made once.
- **A sum per shell.** The radial average times entry 6.
- **The arithmetic per shell of the prior**, and the tables of the STAR
  files. A few dozen values, on the host.
