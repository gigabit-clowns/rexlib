# A0 findings (working log)

Raw log of the spike, written as it runs. Each entry says the toolkit, the
command and the result. The report to the user is made from this file.

Machine: Debian 12, glibc 2.36, g++ 12.2 as nvcc's host compiler, RTX A500
(sm_86), driver 535.309.01. Bare experiments: `bare/build.sh <toolkit>
<file.cu> <output> [flags]`, outputs in `/tmp/rexlib-a0/bare`.

## Setup

- 12.0.1 from the redistributable archives (`cuda_nvcc`, `cuda_cudart`,
  `cuda_cccl`), unpacked into `~/opt/cuda-12.0`. The archives name the
  library directory `lib`; nvcc links with `-L<root>/lib64`, so a bare link
  fails until `lib64 -> lib` exists. Header locations: `cuda_fp16.h` is in
  `cuda_cudart`, `cuda/std/complex` in `cuda_cccl`, `crt/host_defines.h` in
  `cuda_nvcc`.
- A 12.0.1 build runs on driver 535 (every bare run below).

## E1 One header, host and device (12.0.1)

- `portable/portable.hpp`, `numerical.hpp`, `functors.hpp`: written to
  C++14, macros empty by default. Host build and run as C++14, 17, 20 and 23
  under g++ 11, g++ 12 and clang 14 with `-Wall -Wextra -Wpedantic -Wundef
  -Werror`: all pass (`/tmp/rexlib-a0/bare/host_use.cpp`).
- With the macros left empty a `.cu` that launches the kernel does not
  compile ("a host function call cannot be configured"), as it should.
- All three ways of supplying the expansion compile and give identical
  binaries (same size, same results) from a bare command line:
  (a) `"-DREXLIB_PORTABLE_FUNCTION=__host__ __device__" -DREXLIB_KERNEL_ENTRY=__global__`,
  (b) `-include <path>/cuda/portable_configuration.hpp`,
  (c) `-I <spike> "-DREXLIB_PORTABLE_CONFIGURATION=<cuda/portable_configuration.hpp>"`.
  Still to try through CMake and ninja, and under ccache.
- `e1_one_header.cu`: `add`, `floor_div`, `round_half_to_even` on the device
  against the same header on the host and against the CPU backend's own
  helpers (`src/backends/cpu/numerical`). int8, uint16, int32, int64,
  float32, float64: every value equal. The planted difference is caught.
- **float32 NaN bits differ.** Where a float32 result is a NaN, the device's
  bits differ from the host's (529 of 69,696 sums: every NaN operand and
  inf - inf). float64 NaNs have the same bits. A comparison of floats has to
  treat NaN as a class, not as bits.
- **`using std::conj` needs `<complex>`.** A portable helper cannot name
  `std::conj` without including the host's `<complex>`. Calling `conj(x)`
  with no using-declaration works on both sides: only complex types reach
  that overload, and argument-dependent lookup finds `std::conj` or
  `cuda::std::conj`. `using std::abs; abs(x)` with `<cmath>` works for reals
  and for both complex types.
- **Overloading on a complex type.** The CPU overloads on `std::complex<T>`.
  Portable code cannot name it; the spike uses a structural trait
  (`is_complex_value`: has `real()` and `imag()`) with `enable_if`. Works on
  the host with `std::complex` and on the device with `cuda::std::complex`.

## E2 Element model (12.0.1)

- `cuda/element_model.hpp`. Inside `namespace rexlib::cuda` the name `cuda`
  is the plugin's namespace: CCCL's has to be written `::cuda::std::complex`.
- A kernel cannot use `float16_t` (all members are in librexlib). The spike
  types kernels on `struct half_bits { unsigned short bits; }` and the
  launcher casts the buffer pointer. Complex buffers are read as
  `::cuda::std::complex<T>` through a pointer cast.
- **Half conversion matches the CPU's exactly** (`e2_half.cu`):
  `__half2float` against half 2.2.1's software conversion for all 65,536
  halves: 0 differ, apart from the bits of the 2,046 NaNs. `__float2half`
  for all 2^32 floats: 0 differ, apart from NaN inputs (16,760,830 of the
  16,777,214 NaNs give other NaN bits). Planted difference caught. 8.5 s.
- **Mathematics, device against host** (`e2_math.cu`, 200,000 random values
  per function, results in `/tmp/rexlib-a0/bare/e2_math_fmad.txt` and
  `e2_math_nofmad.txt`):
  - Exact on float32 and float64: `abs floor ceil trunc sqrt fmod copysign
    fmax`, `* /`, `floor_div`, `round_half_to_even`, `sign_of`.
  - Within 3 units of the last place: every other real function tried
    (`cbrt sin cos tan exp exp2 expm1 log log2 log10 log1p sinh cosh tanh
    asin acos atan asinh acosh atanh pow atan2 hypot`).
  - **Contraction.** `x - floor(x / y) * y` differs by up to 20,480 units of
    the last place with nvcc's default `--fmad=true` and is bit-identical
    with `--fmad=false`. Nothing else in the real table changes.
  - Complex (`::cuda::std::complex` against `std::complex` of libstdc++):
    `+`, `*` and `conj(x) * y` exact. `/` within 2.4 eps of the modulus
    (thousands of units of the last place in a small component). `sign`
    1.4 eps, `abs` 2 ulp. `sqrt exp sin cos sinh cosh` within 3 eps of the
    modulus; `log pow` about 30; `asin acos atan asinh acosh atanh` up to
    127; `tan tanh` up to 3,500 (near their poles). `--fmad=false` changes
    none of these materially.
- **A host instantiation of a host-device functor warns.** When a `.cu`
  instantiates a `__host__ __device__` functor with `std::complex` on its
  host side, nvcc warns 20011/20014 ("calling a __host__ function from a
  __host__ __device__ function is not allowed"). It compiles and runs. A
  `.cu` that only instantiates device types does not hit it.
- **Compile probes** (`e2_probe.cu`, one facility inside a host-device
  function reached from a kernel):
  - Fine on float and double: `isnan isfinite isinf signbit llround fmax
    copysign pow atan2 hypot fmod`, and everything `e2_math.cu` ran.
  - **`constexpr` host functions**: `std::min`, `std::max`,
    `std::numeric_limits<T>::max()` and the like,
    `std::array::operator[]`. Called from a host-device function nvcc warns
    (20013 or 20015) and the code works; called directly from a kernel it
    is an error. `--expt-relaxed-constexpr` removes both.
  - **`std::isgreater` compiles the same way and is wrong** (found after
    the spike, by running it): with 12.9 it and the other quiet
    comparisons, `isless`, `islessequal`, `isgreaterequal`,
    `islessgreater` and `isunordered`, answer false for every pair in a
    kernel. The code 12.9 and 13.4 generate for `isgreater` stores a
    constant 0.
  - `::cuda::std::complex`, unqualified: `arg conj abs norm log10 pow ==
    real()` all compile. `std::arg(x)` and `std::conj(x)`, as the CPU
    writes them, cannot: the names do not exist without `<complex>`, and
    with it they do not take a `cuda::std::complex`.
- A `-D` whose value has a comma does not survive nvcc's command line
  (`-DNAME=f(x, y)` arrives broken). A value with a space does.

## E3 Philox (12.0.1)

`portable/philox.hpp` is the CPU's three `.inl` files with the macro on each
function; `e3_philox.cu` compares 4,194,304 counters (small ones and ones
that use the high word, 1,024 keys) with `src/backends/cpu/random`.

- Blocks: 0 differ. Derived keys: 0 differ. Planted difference caught.
- Normal deviates: 13.8% differ, by at most 3 units of the last place
  (`log`, `cos`, `sin`).
- With `std::array` as the block the kernel does not compile (4 errors:
  `operator[]` is a `constexpr` host function) unless
  `--expt-relaxed-constexpr` is given. With a plain aggregate block it
  compiles with no flag and no warning. Same bits either way.

## E4 Boost.Math constant in a kernel (12.0.1, Boost 1.92)

`e4_boost.cu`: `value * boost::math::constants::degree<T>()` and
`value * boost::math::double_constants::pi`, device against host: equal for
float32 and float64 in every configuration.

- Default: compiles and runs, with warning 20013 on `degree<T>()`.
- `--expt-relaxed-constexpr`, or `-DBOOST_MATH_ENABLE_CUDA`: no warning.
- `double_constants::pi`, a variable, needs nothing.
- Boost.Math's include directory alone is enough (11 MB of headers; it
  falls back to standalone when Boost.Config is absent).
- Dependency: the plugin vendors no Boost.Math and no installed rexlib
  header includes Boost. A portable functor that calls a Boost constant
  makes Boost.Math something every backend's build has to find.

## CI's toolchains, compile only (containers)

`containers/Containerfile.*` hold exactly what CI installs
(`cuda-nvcc-X-Y`, `cuda-cudart-dev-X-Y`, the distribution's g++);
`containers/compile_all.sh` compiles every spike unit with `-c`.

- Ubuntu 24.04, g++ 13.3, nvcc 12.9.86: everything compiles as C++17 and as
  C++20. Ubuntu 26.04, g++ 15.2, nvcc 13.4.92: the same.
- **CCCL comes with CI's two packages already.** On 12.9
  `cuda-cudart-dev-12-9` pulls `cuda-cccl-12-9` (`cuda/std`, thrust, cub
  under `targets/x86_64-linux/include`). On 13.4 it pulls `cccl-13-4`, and
  the headers are no longer under `include/cuda/std`; nvcc finds them
  itself. A1 has no package to add; "CCCL in CI's packages" of the roadmap
  is moot.
- `std::array::operator[]` in a kernel is still an error without
  `--expt-relaxed-constexpr` on 12.9 and 13.4.
- `e2_math.cu` as C++20 warns 27 times more than as C++17 (20013/20015:
  libstdc++'s `std::complex` operators are `constexpr` in C++20, so the
  host instantiations of host-device functors now count as "constexpr host
  function" calls). Only the test's own host side; no device unit warns.

## E0 Build (in progress)

- **Architectures and the driver** (`bare/e0_run.sh`, 12.0.1, sm_86 card):
  `-arch=sm_86`, `all-major`, `all` and native code for sm_80 alone run
  with a 0.1 ms first launch. `-arch=sm_75` (what CI passes) and
  intermediate code alone run after a 22 ms compilation at load. Native
  code for sm_75 alone does not run ("no kernel image is available"):
  native code serves its own major family only.
- **Today's plugin under 12.0.1 + g++ 12** (`a0-debug`, CMake 3.25.1,
  `CMAKE_CUDA_ARCHITECTURES=86`): builds unchanged, 137 of 137 tests pass on
  the GPU, none skipped. FindCUDAToolkit accepts the unpacked archives.
- **Exported symbols today**: `nm -D --defined-only librexlib-cuda.so`
  lists 11,293 (409 functions, 10,443 weak). `plugins.md` says two.
- **The first `.cu` needs CMake 3.25.2.** With a `.cu` in
  `rexlib-cuda-objects`, CMake 3.24.0 (the plugin's minimum, and CI's pin on
  the CUDA 12 row) and 3.25.1 (Debian 12) stop at generation: "Target
  requires the language dialect CUDA20, but CMake does not know the flags".
  3.25.2, 3.31.6 and 4.0.3 generate. Nothing sets `CMAKE_CUDA_STANDARD`:
  the CUDA dialect follows `CMAKE_CXX_STANDARD 20`, required. Every `.cu`
  gets `-std=c++20`.
- **A 12.9 build runs on driver 535 only through native code.**
  `bare/e0_run.sh ~/opt/cuda-12.9`: native code for sm_86, for sm_80,
  `all-major` and `all` run (first launch 0.1 ms). Everything that needs
  compilation at load fails at the first launch with "the provided PTX was
  compiled with an unsupported toolchain": the default architecture,
  `-arch=sm_75` (CI's flag: sm_75 native code plus intermediate code, and a
  7.x image does not serve an 8.x card), and intermediate code alone. So
  NVIDIA's "12.x needs driver 525" holds for native code, and the roadmap's
  "driver 535 stops at 12.2" holds for load-time compilation. On this
  machine every 12.9 build names `86` (or `all-major`).
  Consequence for A1: a wheel built with 12.9 serves an older driver only
  on the families it carries native code for; intermediate code is a
  fallback for drivers at least as new as the toolkit.
- `all-major` and the default architecture under 12.9 print "Support for
  offline compilation for architectures prior to '<compute/sm/lto>_75' will
  be removed in a future release (Use -Wno-deprecated-gpu-targets to
  suppress warning)".
- 12.9.1 from the full installer, without sudo:
  `sh cuda_12.9.1_575.57.08_linux.run --silent --toolkit
  --toolkitpath=$HOME/opt/cuda-12.9 --no-man-page`. 9.4 GB. It warns that
  it cannot write `/usr/local/cuda` (the symlink), `/etc/ld.so.conf.d`,
  `/var/log`; as root it would. It opens an xterm and leaves it open when
  done. md5 checked against NVIDIA's.

## The bare experiments again under 12.9.1 (native code for sm_86)

Same commands, `-arch=sm_86`, outputs in `/tmp/rexlib-a0/bare/12.9`.

- E1: all equal, planted difference caught.
- E2 half: identical counts to 12.0.1 (0 differ outside NaN).
- E2 mathematics: same picture. Contraction again only changes
  `x - floor(x / y) * y` (20,480 ulp to 0) and complex division slightly.
  **The device's own results change between toolkits**: float32 `asin acos
  atan pow` differ from the host in fewer places under 12.9 than under 12.0
  (pow: 39% of values to 6%), so a kernel's bits are not stable across
  toolkit versions either.
- E3: blocks and keys exact; normal deviates at most 3 ulp, with or without
  contraction; `std::array` still needs `--expt-relaxed-constexpr`.
- E4: as under 12.0.1.

## E0 Build, continued (12.9.1, g++ 12, CMake 3.25.2, `CMAKE_CUDA_ARCHITECTURES=86`)

- Today's plugin under 12.9.1: builds unchanged, 137 of 137 tests pass on
  the GPU.
- **What CMake hands nvcc for a `.cu`**: `nvcc -forward-unknown-to-host-compiler
  -ccbin=g++-12 <definitions> -isystem=<rexlib install>/include
  -isystem=<toolkit>/include -g --generate-code=arch=compute_86,code=[compute_86,sm_86]
  -Xcompiler=-fPIC -Wall -Wextra -Wpedantic -Wundef -std=c++20 -x cu
  -rdc=true -c`. rexlib's installed headers arrive as system headers.
- **Today's warning flags break the first `.cu`.**
  - `-Wpedantic` reaches g++ on nvcc's generated source: 263 warnings per
    unit, "style of line directive is a GCC extension".
  - With `REXLIB_CUDA_WARNINGS_AS_ERRORS=ON` (as CI builds), nvcc stops:
    "Value '-std=c++20' is not defined for option 'Werror'". nvcc's own
    `-Werror` takes a value and swallows the next argument.
  - What works: for CXX the flags as today; for CUDA `-Wall -Wextra
    -Wundef`, `-Werror all-warnings` (nvcc's) and `-Xcompiler=-Werror`
    (the host compiler's). Both spike units then compile with no warning.
- **Device link and the unit tests.** With `CUDA_SEPARABLE_COMPILATION ON`
  on `rexlib-cuda-objects` (as today), the module links
  (`cmake_device_link.o`) but `rexlib-cuda-unitary-tests`, built from the
  same objects, does not: undefined `__cudaRegisterLinkedBinary_*`. Two
  fixes, both tried, both pass 139 of 139 tests on the GPU:
  - `CUDA_RESOLVE_DEVICE_SYMBOLS ON` on the test executable;
  - `CUDA_SEPARABLE_COMPILATION OFF`: no device link is needed anywhere.
    Each `.cu` then carries its own kernel image (three images in the
    module instead of one), and a kernel instantiated in two units exists
    twice (kernel image 99.6 KB against 92.3 KB for the two spike units).
    With separable compilation the device linker keeps one copy.
- Definition (a) of the portable macros survives CMake and ninja:
  `-DREXLIB_PORTABLE_FUNCTION="__host__ __device__"`.

## E5 Launch table (12.9.1)

`launch_table.hpp` (shared), `launch_table.cpp` (host),
`add_launch_table.cu`, `floor_divide_launch_table.cu`,
`tests/unitary/src/spike/test_launch_table.cpp`.

- A `.cu` defines `const std::array<launcher, 16>` indexed by
  `numerical_type`, null where the operation has no entry; a host `.cpp`
  reads it; the unit tests launch through it on a stream: int32, float16
  (stored as the library's `float16_t`, seen by the kernel as 16 bits),
  complex_float32 (stored as `std::complex`, seen as
  `::cuda::std::complex`), boolean. 71 assertions pass.
- A `.cu` includes `<rexlib/core/numerical/numerical_type.hpp>` and the
  plugin's `hardware/error.hpp` (`REXLIB_CUDA_CHECK`) without trouble.
- The tables land in `.data.rel.ro`: constant data, no initializer of
  their own. Each `.cu` does add one static initializer of nvcc's,
  `__sti____cudaRegisterAll()`, which registers its kernel image with the
  runtime when the module loads.
- **Visibility.** Exported dynamic symbols of the module: 11,369 today.
  With `CXX_VISIBILITY_PRESET` and `CUDA_VISIBILITY_PRESET` hidden (CMake
  passes nvcc `-Xcompiler=-fvisibility=hidden`): 8,650, almost all from the
  static dependencies (fmt, spdlog, Boost). Adding
  `-Wl,--exclude-libs,ALL`, as the core does: 40, of which the two entry
  points are the only functions; the rest is type information of rexlib's
  interfaces. The tables stay reachable across `.cu` and `.cpp` inside the
  module, and all 139 tests pass.
- **No driver.** In a container with the 12.9 runtime, no `libcuda.so` and
  no device nodes (as CI's runners), the unit test executable and the
  module, both carrying kernels, start and run: unitary 101 passed and 27
  skipped, integration 3 passed and 8 skipped, with separable compilation
  on and off. nvcc's registration initializer tolerates a missing driver.

## E1, the build side (12.9.1, CMake 3.25.2, ninja)

- All three ways of supplying the macros work through CMake:
  `target_compile_definitions` with `$<COMPILE_LANGUAGE:CUDA>` and a value
  with a space; `target_compile_options` with `SHELL:-include <header>`;
  one definition naming a header, `<...$<ANGLE-R>`.
- ccache 4.7.5 as `CMAKE_CUDA_COMPILER_LAUNCHER` caches nvcc with each of
  them (second build: 2 of 2 hits). With the two header ways the header is
  among ninja's dependencies of the object, and a change in it recompiles
  and misses the cache, as it must.
- A host `.cpp` of the tests includes the portable functors with the empty
  expansion in the same executable as the `.cu` objects that include them
  with the device expansion: links and runs.
- **Installed portable headers are system headers to a plugin.** A portable
  function that calls `std::min` warns (20013) and fails under `-Werror
  all-warnings` when its header comes with `-I`; with `-isystem`, which is
  how `rexlib::rexlib` hands its include directory to the plugin, nvcc says
  nothing at all. The plugin's build cannot hold shared code to the
  device's rules; the core's own build never compiles for a device. Some
  build has to compile the portable tree for a device with the headers as
  its own.

## E6 Two-pivot: the converting copy (12.9.1)

`copy_launch_table.cu`: a 16 by 16 table of launchers, destination by
source. Equal types go to an identity kernel over `bytes<sizeof(T)>` (five
kernels for the sixteen types); a complex source has no entry for a real
destination; the other 201 pairs instantiate a converting functor between
compute types. Each entry carries both kernel paths.

- Correct against the CPU's `cast` (`bare/e6_copy.cu`, 1,000 values each,
  through the linear path and through the strided walk with negative
  strides): float16 from float64, complex_float32 from int32, boolean from
  float32, int8 from float16, complex_float16 from complex_float64, float32
  from uint64, and an erased float64 copy. All equal.
- Cost of the one translation unit, native code for one architecture
  (`bare/measure.sh`): 412 kernels, 10.9 s, 342 MB peak, object 3.7 MB.
  Figures per architecture list are in E8.

## E8 Cost of device code (12.9.1 unless said, g++ 12, `-O3`)

`bare/e8_generate.py` writes one unit per operation: a launch table over
the operation's element types, each entry instantiating both kernel paths
of `elementwise_kernels.hpp` (contiguous or broadcast, and the general
walk over a flattened layout of rank up to 8). `bare/measure.sh` gives
wall time, the peak memory of the compile's control group, sizes and
kernel counts; `bare/e8_run.sh` is the matrix. Results in
`/tmp/rexlib-a0/e8/results-12.9.txt`. Times on this laptop, back to back.

| Unit | Kernels | One architecture | `all-major` (7 native) | 75, 80, 90, 100, 120 |
|---|---|---|---|---|
| `add` (16 types) | 32 | 2.7 s, 0.22 MB | 9.4 s, 1.8 MB | 7.2 s, 1.4 MB |
| `exp` (6 inexact types) | 12 | 2.3 s, 0.11 MB | 8.2 s, 1.0 MB | 6.3 s, 0.8 MB |
| `pow` (6 inexact types) | 12 | 2.5 s, 0.17 MB | 9.5 s, 1.4 MB | 7.2 s, 1.1 MB |
| converting `copy` (16 x 16) | 412 | 10.8 s, 2.7 MB | 58.0 s, 26.1 MB | 45.8 s, 20.5 MB |
| `arithmetic` category, 9 operations in one unit | 252 | 8.1 s, 1.8 MB | 40.0 s, 16.1 MB | 30.5 s, 12.3 MB |

Sizes are the kernel image (`.nv_fatbin`); the object adds 3% to 30%.

- **Per kernel**: about 7 KB of image and 25 ms of compile per
  architecture, on top of about 2.2 s per translation unit (the host
  compiler and nvcc's front end on the headers).
- **The general walk is the size.** In `add` for sm_86 a contiguous kernel
  is 744 bytes of code and a strided one 7,448. The functor hardly
  matters: `add`, `exp` and `pow` kernels are within a factor of 1.5.
- **Intermediate code is cheap to carry**: native code alone for sm_86 is
  6% smaller than native plus intermediate.
- **`-arch=sm_75`, CI's flag**, costs the same as `sm_86`.
- **Peak memory**: 292 MB for every small unit (the host side dominates);
  550 MB for the category unit and 784 MB for `copy` under `all-major`.
- **One unit per operation or per category**: nine units take 23.5 s in
  total for one architecture against 8.1 s for one unit holding all nine
  (84.8 s against 40.0 s under `all-major`); the objects add up to the
  same size. Per-operation units cost about three times the CPU time and
  parallelize; neither needs a unit per element type.
- **Debug** (`-g`, as CMake's Debug): the same kernel image, a larger
  object (host debug information), slightly faster.
- **nvcc 13.4** (container, g++ 15): knows sm_75 to sm_121; its
  `all-major` is six native images (75, 80, 90, 100, 110, 120). Same times
  and sizes as 12.9's `all-major` within 2% (16.6 MB for the category
  unit). 12.9's `all-major` is 50, 60, 70, 80, 90, 100, 120 and warns that
  architectures before 75 will be removed.
- **Compression**: the category object under `all-major` is 16.7 MB and
  1.17 MB gzipped (14 to 1). A wheel is small; the installed module is not.
- **Extrapolation, not a measurement**: the nine arithmetic operations
  average 28 kernels. 76 elementwise programs at that rate are about 2,100
  kernels, and with `copy` about 2,500: about 18 MB of kernel image per
  architecture, about 160 MB under `all-major` and about 120 MB for the
  five-architecture list, before any other family; roughly a twelfth of
  that inside a wheel. Compile: about 1.5 minutes of CPU per architecture,
  7 minutes under `all-major`.
- **Load-time compilation** (12.0.1, the only toolkit whose intermediate
  code this driver accepts; `CUDA_CACHE_DISABLE=1`): a process that uses
  the 412-kernel `copy` unit takes 0.07 s with native code and 2.8 s when
  the driver has to compile the unit first. Lazy or eager module loading
  makes no difference at this size.

## E9 The floor: nvcc 12.0.1

Everything above was first written and run under 12.0.1 with g++ 12.2:
E1 to E4, the launch tables, the copy table and the E8 units compile, and
the bare experiments give the same results as under 12.9.1. Today's plugin
builds and passes its 137 tests. Nothing in the spike needed a newer 12.

## E7 Sanitizers and coverage (12.9.1; in progress)

- **compute-sanitizer 12.9 works on driver 535.** `planted.cu` holds a
  kernel that writes ten elements past its output. A plain run of its
  hidden test passes. `compute-sanitizer --tool memcheck
  rexlib-cuda-unitary-tests "[.planted-device]"` reports 11 errors
  ("Invalid __global__ write of size 4 bytes ... out of bounds"), names
  the kernel and the host frames with file and line (`planted.cu:18`,
  `planted.cu:44`, Debug build) and exits non-zero. The whole unitary suite
  under it: 0 errors, exit 0, about a second.

## E1 Device assert (12.9.1)

`bare/e1_assert.cu`: `REXLIB_ASSERT` (plain `assert`) in a portable
function that a kernel calls. A failing assertion prints file, line,
function, block and thread for every failing thread on the standard error
stream; the launch reports no error, the next synchronization returns
"device-side assert triggered", and so does every later call: the context
is lost. With `-DNDEBUG` the assertion is compiled out, as on the host.
- **Address and undefined-behaviour sanitizers, CI's pairing** (preset
  `sanitize`, clang 14 for C++, nvcc with g++ 12 as host compiler, the
  three spike `.cu` in the objects): builds; unitary 128 cases and
  integration 11 cases pass on the GPU with
  `ASAN_OPTIONS=protect_shadow_gap=0`.
  - The preset sets `CMAKE_CXX_FLAGS` only, so the host code of a `.cu` is
    not instrumented: the heap overflow planted in `planted.cu` (a write
    one past a `new int[16]`) **passes unnoticed**.
  - With `CMAKE_CUDA_FLAGS="-Xcompiler=-fsanitize=address
    -Xcompiler=-fsanitize=undefined -Xcompiler=-fno-sanitize-recover=all
    -Xcompiler=-fno-omit-frame-pointer"` the `.cu` host code is
    instrumented by g++ and links with clang's runtime: the planted
    overflow is reported with `planted.cu:32`, and the 128 cases still
    pass. `-Xcompiler` splits its value at commas, so
    `-fsanitize=address,undefined` has to be two flags.
  - nvcc 12.9 takes clang 14 as its host compiler (`-ccbin clang++-14`) and
    the same instrumentation works (bare check on `planted.cu`). In an
    existing build directory a new `CMAKE_CUDA_HOST_COMPILER` is silently
    ignored; it has to be set at the first configure.
  - Host sanitizers do not see device memory: the planted kernel overflow
    passes under them. That one is compute-sanitizer's.
- **Coverage** (preset `coverage`, g++ 12, gcovr 8.8 as CI pins it):
  - As the preset is (`--coverage` in `CMAKE_CXX_FLAGS` only): builds, 139
    tests pass, and gcovr reports the plugin as before (881 of 931 lines,
    94%). The `.cu` files, and the headers only they include, are absent
    from the report: neither covered nor uncovered.
  - With `CMAKE_CUDA_FLAGS=-Xcompiler=--coverage` the `.cu` objects get
    their `.gcno` and `.gcda`, and **gcovr stops**: "Cannot open source
    file /tmp/tmpxft_..._add_launch_table.cudafe1.stub.c", nvcc's temporary
    source, gone after the compile. With
    `--gcov-ignore-errors=no_working_dir_found` gcovr finishes and the
    `.cu` files are again absent.
  - So host code written in a `.cu` is not measured either way; what should
    be covered belongs in a `.cpp`.
  - Unrelated to CUDA: with the build directory outside the repository
    gcovr also trips on the vendored Catch2's objects; pointing it at the
    plugin's `src` and `tests` object directories avoids that.
- **Thread sanitizer** (preset `sanitize-thread`, clang 14 for C++, `.cu`
  host code not instrumented, `tests/tsan.supp`): builds, starts and passes
  on the GPU, 128 unitary cases, no report.
