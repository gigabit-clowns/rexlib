# The CUDA plugin of rexlib

The CUDA hardware backend of [rexlib](../../README.md), a high-performance
Cryo-EM and Cryo-ET image processing library. It is a plugin: a shared object
that rexlib's plugin manager loads at run time, which registers a CUDA
`device_backend`, built against an installed rexlib as any third-party plugin
is.

From Python, install it as an extra of rexlib, for CUDA 12 or 13, on Linux
x86_64 or aarch64:

```
pip install "rexlib[cuda12]"
```

From C++, install the library, then build the plugin against it from the root
of the repository:

```
cmake -S . -B build/rexlib -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build/rexlib --parallel
cmake --install build/rexlib --prefix build/rexlib-install
cmake -S plugins/cuda -B build/cuda -Drexlib_ROOT=build/rexlib-install
cmake --build build/cuda --parallel
cmake --install build/cuda --prefix build/rexlib-install
```

It runs `fill`, and so `full`, `zeros` and `ones`, on arrays in the device's
memory and in page locked host memory, and `copy`, converting between element
types as the CPU does, between any of those and the CPU's memory: so
`to_device`, `to_host` and their `_copy` forms work on a CUDA context. It
runs these elementwise operations on arrays in either of the device's
memories:

| Category | Operations |
|---|---|
| arithmetic | `abs`, `add`, `divide`, `divmod`, `floor_divide`, `modulo`, `multiply`, `negate`, `sign`, `subtract` |
| bitwise | `bitwise_and`, `bitwise_not`, `bitwise_or`, `bitwise_xor`, `left_shift`, `right_shift` |
| compare | `equal`, `greater`, `greater_equal`, `less`, `less_equal`, `not_equal` |
| complex | `angle`, `conjugate` |
| creation | `arange`, `linspace` |
| floating_point | `copysign`, `sign_bit` |
| logical | `is_finite`, `is_inf`, `is_nan`, `logical_and`, `logical_not`, `logical_or`, `logical_xor` |
| power | `abs2`, `cbrt`, `exp`, `exp2`, `expm1`, `log`, `log10`, `log1p`, `log2`, `power`, `reciprocal`, `sqrt`, `square` |
| random | `fold_in_key`, `split_key` |
| rounding | `ceil`, `floor`, `round`, `trunc` |
| selection | `clip`, `maximum`, `minimum`, `where` |
| trigonometric | `acos`, `acosh`, `asin`, `asinh`, `atan`, `atan2`, `atanh`, `cos`, `cosh`, `degrees`, `hypot`, `radians`, `sin`, `sincos`, `sinh`, `tan`, `tanh` |

It also runs the reductions `all`, `amax`, `amin`, `any`, `argmax`,
`argmin`, `count_nonzero`, `logsumexp`, `mean`, `product` and `sum`, along
any set of axes, kept or not, `vecdot`, along one axis of two operands
whose other axes broadcast, the matrix products `matmul`, `matvec` and
`vecmat`, of every arithmetic type but the halves, `softmax`, along any set of axes, and the scan
`cumulative_sum`, along one axis, on arrays in either of the device's
memories. Of the EM operations, it runs the contrast transfer functions
`ctf_1d` and `ctf_2d`, `translate_half_spectrum_2d`, `resize_half_spectrum_2d`
and `resize_half_spectrum_3d`, `radial_half_spectrum_2d` and
`radial_half_spectrum_3d`, `half_spectrum_radial_average_2d` and
`half_spectrum_radial_average_3d`, `half_spectrum_radial_count_2d` and
`half_spectrum_radial_count_3d`, `half_spectrum_radial_power_2d` and
`half_spectrum_radial_power_3d`, `half_spectrum_radial_cross_power_2d` and
`half_spectrum_radial_cross_power_3d`, `half_spectrum_radial_correlation_2d`
and `half_spectrum_radial_correlation_3d`, the gridding correction
`correct_gridding_3d`, the extraction of slices `extract_slices`, and their
insertions `insert_slices`, `insert_weighted_slices` and `insert_ctf_slices`.

Every other operation is still the CPU's alone. The integration tests check,
on a GPU, that each of them agrees with the CPU over random values and every
layout and memory it accepts. They agree bit for bit, except where a result
comes from the mathematical library, whose functions are within a few units
in the last place of the CPU's, or is complex and comes from complex
arithmetic or a complex function: it then agrees within a few rounding
errors of its modulus, and a zero part of it may differ in sign, as may an
infinite part beside a NaN one. The power of a complex value agrees within
a few rounding errors for each unit of its exponent times the logarithm of
its base. A floating point sum adds its terms in another order than the
CPU's, so it agrees within the rounding errors of a sum in any order:
exactly where its terms are whole numbers small enough that no partial sum
rounds. A floating point product or mean agrees likewise within the
rounding errors of its own in any order, `logsumexp` within those of
its exponentials, its sum and its logarithm, `softmax` within those of
its exponentials, its divisor and its quotient, and `vecdot` within those of
its products and their sum, whichever products the device fuses into an
addition where the CPU rounds both, as it does a complex product's; each
element of a floating point matrix product agrees likewise, as the
`vecdot` of a row and a column, except that a zero may differ in sign and
an element with a part that is not finite agrees with any other such
element, since the CPU gives those by the path its products take; an
integer product agrees bit for bit. A
floating point `cumulative_sum` agrees within the rounding errors of a sum
in any order of the elements up to each, and in half precision within
those of the CPU, which rounds every partial sum to half precision where
the device adds in single precision. The other reductions agree
bit for bit. Every reduction and scan gives the same bits on every run on
the same device.
A result that the CPU gives as the largest finite value may be infinite on
the device, as `hypot` of that value is in double precision.
A contrast transfer function agrees within the rounding errors of the terms
of its phase, whichever the device fuses, and those of the sines. An
extracted slice agrees within the rounding errors of the weighted sum of
the voxels around each sample, which it adds in another order, and of
its phase, which it evaluates in one factor where the CPU takes one per
axis; a zero may differ in sign.

The complex functions of the device are those of the CCCL the plugin is
built with, its own whatever the toolkit, so they compute the same under
every CUDA.

Its conventions are in [AGENTS.md](../../AGENTS.md) and
[docs/agents/](../../docs/agents/).
