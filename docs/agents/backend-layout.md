# Backend layout

How the sources of a backend are arranged: the roles a file can play, the
order they depend in, and where a new program, skeleton, helper or library
adaptor goes. The CPU backend, `src/backends/cpu/`, is the instance
described here; the CUDA plugin, `plugins/cuda/src/`, follows the same
scheme as its programs arrive.

## Roles

The roles are a closed set. A file sits in the directory of its role, and a
role includes only the roles above it in this table. `config.hpp` is a leaf
that any role may include, holding every tunable of the backend as a macro
the build may override, and the plugin class at the root is the bottom,
composing everything.

| Role | Holds | On CUDA |
|---|---|---|
| `numerical/` | Element semantics: how a single value of the backend's element types behaves. Loading, storing and casting, and a form of a portable helper that only this backend's loops want, such as an ordering test without a branch. On the CPU, the elementary functions over a run of elements in vector form. What is already written for any backend, such as the arithmetic of booleans, the sign, floor division, truthiness, integer powers, half rounding, the ordering of unordered values and the rounded and floor square roots of an integer, is in the `numerical/` of [portable code](#portable-code). Constants and special functions come from Boost.Math | Device-side counterparts |
| `random/` | The random key convention: the Philox generator, key derivation, draws. It does not depend on the backend, so it is the `random/` of [portable code](#portable-code) and no backend has one | The same code, drawing the same bits |
| `hardware/` | The implementation of the hardware interface: device, queue, thread pool, `functor_program` | `hardware/` |
| `dispatch/` | The backend's `program_builder` base, its registry and the registration macro | The same |
| `loops/` | What sees only layouts, pointers and a schedule: loop drivers, scheduling, strides (`strides/`), element indices (`indices/`), layout preparation (`layouts/`) | Launch geometry, grid-stride loops |
| `parameters/<type>/` | The evaluation of a catalog parameter type, mirroring `ops/parameters/`: what is derived from it once, on the host, and the forms that evaluate a run of points. The form that evaluates one point is the `parameters/<type>/` of [portable code](#portable-code) once a kernel has to call it | The same point forms, called from kernels |
| `skeletons/` | Program templates shared by a family of operations, parameterized by what varies between them: a kernel, an algorithm or a policy. They see an operand descriptor or an operation. Each has a directory, and its builder derives from core's `rule_program_builder` | The same |
| `libraries/<library>/<algorithm>/` | The adaptor over one algorithm of one algorithm library, named `<library>_<algorithm>` | `libraries/cufft/fft/`, `libraries/cublas/gemm/` |
| `programs/<category>/` | The program of one operation, in the catalog's category | The same |
| `em/` | `parameters/`, `skeletons/` and `programs/` again, for EM code | The same |

Only `parameters/` and `programs/` grow with the catalog, `skeletons/` with
the families of operations that share a program template, and `libraries/`
with the algorithm libraries.
Nothing else adds a directory to the root.

## Where a helper goes

A helper is code that a program or a skeleton uses but that is neither of
them. It has exactly one of five homes:

1. It defines how a single value behaves: `numerical/`, of the backend when
   it touches storage or needs a dependency, and of
   [portable code](#portable-code) otherwise. A constant or a special
   function is Boost.Math's, not a helper.
2. It draws or derives random bits: `random/`, of
   [portable code](#portable-code).
3. It evaluates a catalog parameter type: `parameters/<type>/`, as
   `em/parameters/ctf_optics/` evaluates `em::ctf_optics`, of
   [portable code](#portable-code) for its value at one point and of the
   backend for the rest.
4. Its meaning comes from one operation's definition: that program's
   directory, as `centred_ball` defines the background of
   `standardize_background`.
5. It belongs to one iteration (its plan, tuning, tiling, culling geometry,
   chunks, row views or phase conventions), or it is written in the kernel
   vocabulary of one skeleton, as `axis_phase` holds the phase convention
   of the Fourier skeleton: that skeleton's directory.

A helper that fits none of them is a design question, not a new directory.
When a second operation needs a helper that sits in a program or a skeleton,
the need it shares names a catalog concept, and the helper moves with that
concept: to `parameters/` once the catalog has the parameter type, or to a
skeleton both programs use.

## The CPU backend

```
src/backends/cpu/
  config.hpp  cpu_plugin.hpp  cpu_plugin.cpp
  numerical/
  hardware/
  dispatch/
  loops/          strides/  indices/  layouts/
  skeletons/      elementwise/  reduction/  reduce_map/  batched_core/
                  lookup/  fourier/  matrix_product/  roll/  scan/
                  scatter/  sort/  top_selection/
  libraries/      eigen/gemm/  pocketfft/fft/
  programs/       arithmetic/  assignment/  bitwise/  compare/  complex/
                  creation/  floating_point/  fourier/  indexing/  linalg/
                  logical/  power/  random/  reduction/  rounding/
                  selection/  sorting/  trigonometric/
  em/
    parameters/   ctf_optics/  gridding_window/
    skeletons/    half_spectrum_radial/  half_spectrum_resize/
                  central_slice/
    programs/     alignment/
                  optics/ctf_1d/
                  optics/ctf_2d/
                  preprocessing/standardize_background/
                  projection/
                  reconstruction/correct_gridding_3d/
                  reconstruction/insert_slices/
                  reconstruction/insert_weighted_slices/
                  reconstruction/insert_ctf_slices/
                  spectrum/
                  spectrum/translate_half_spectrum_2d/
```

The CUDA plugin has `config.hpp`, `cuda_plugin`, `logger.hpp` and
`plugin_hook.cpp` at its root, and below it the roles its programs have
needed so far:

```
plugins/cuda/src/
  numerical/
  hardware/
  dispatch/
  loops/
  skeletons/      batched_core/  core_map/  elementwise/  fourier/  lookup/
                  reduce_map/  reduction/  roll/  scan/  top_selection/
  libraries/      cufft/fft/
  programs/       arithmetic/  assignment/copy/  assignment/fill/  bitwise/
                  compare/  complex/  creation/  floating_point/  fourier/
                  indexing/  linalg/  logical/  power/  random/  reduction/
                  rounding/  selection/  sorting/  trigonometric/
  em/
    skeletons/    central_slice/  half_spectrum_radial/
    programs/     alignment/  optics/  projection/  reconstruction/
                  spectrum/
```

## Rules

1. A file goes where its nature puts it, never where its user is. Its nature
   is what defines it: a value's semantics, the random convention, a
   parameter type, an operation or an iteration.
2. A file that sees only layouts, pointers and a schedule belongs to
   `loops/`. One that sees an `operand_descriptor` or an operation belongs to
   a skeleton.
3. What decides which elements an iteration visits goes with the iteration.
   An object built while planning and evaluated in the loop is one object,
   and stays in one place.
4. No directory is named after a discipline (`math/`, `physics/`, `utils/`,
   `common/`), nor after "operation" or "op", the noun "dispatcher", or
   "routine". A role reusing a framework name (`numerical/`, `random/`,
   `hardware/`, `dispatch/`, `parameters/`) is that concept's backend side.
5. Code is EM if it includes `<rexlib/em/...>`, and its internals go with it
   under `em/`. Nothing outside `em/` includes `<rexlib/em/...>` or a file
   under `em/`.
6. Skeletons, adaptors and programs may include catalog headers
   (`<rexlib/ops/...>`, `<rexlib/em/...>`). A parameter evaluator includes
   its parameter type. `numerical/`, `random/`, `hardware/`, `dispatch/` and
   `loops/` include none.
7. Libraries come in two kinds.
   - An algorithm library computes something for the backend: Eigen,
     pocketfft, MKL, pdqsort; cuFFT and cuBLAS on CUDA. It gets an adaptor
     directory per algorithm under `libraries/`. An adaptor may include
     what a skeleton defines for its policy, such as its plan; a skeleton
     never includes an adaptor. A skeleton takes the algorithm as a policy,
     and the program passes the adaptor in.
   - A programming library is a way to write code: Highway; cub on CUDA. Any
     role may use it, as it uses the standard library. Code in Highway goes
     where the rules above put it: the elementary functions are in
     `numerical/`, and a kernel is in its program's directory. Either is
     handed the pointers and the count of a run, and its code compiled once
     per target lives in a `.cpp` there, which its `CMakeLists.txt` compiles
     with `-ffp-contract=off`, so that every copy of an expression rounds
     alike. No `loops/` or `skeletons/` header is included inside a
     per-target region, and the target is resolved once, by the kernel
     factory when the program is built, or by an object made per image or per
     slice in its constructor, never in a run.
8. Sibling skeletons may include each other's plans and functors, as long as
   the includes form no cycle. A program includes no other program's files.
9. A program is `programs/<category>/<operation>_program.cpp`. A program of
   more than one file gets a directory, `programs/<category>/<operation>/`,
   per element type translation units included. The catalog category decides
   the directory, never the skeleton the program uses. Its `CMakeLists.txt`
   adds the sources to `rexlib-cpu-programs-obj`, the component of the
   programs; the rest of the backend is `rexlib-cpu-obj`. On CUDA a program
   is the builder, in a `.cpp`, and the kernels, in a `.cu`, so a program
   that a skeleton instantiates is the pair
   `programs/<category>/<operation>_program.cpp` and
   `<operation>_launch_table.cu`, in the directory of its category, and one
   with more files than those gets its directory (see
   [CUDA conventions](cuda-conventions.md)).
10. Tests and benchmarks mirror the tree. A test may include any role. A
    header with a function body has a test file of its own,
    `test_<header>.cpp`. A program has none: the conformance cases of its
    operation test it, on whatever device runs them, and what only this
    backend promises beyond them is tested under
    `tests/integration/src/backends/<backend>/`.
11. A program is compiled once per element type and, for an elementwise
    one, once per combination of the strides of its operands, three to the
    power of their number. An operation of many operands widens a type in
    its function rather than through one more pivot, and a program whose
    grid is heavy gets a translation unit per element type.
12. A joint layout built without reordering walks its first axis fastest. A
    plan that wants the last axis innermost and must keep the order builds
    the layout over the axes reversed.
13. A plan under a backend's `src/` checks no argument of an operation. What
    the operation's rules, the builder's `get_suitability` or the builder
    itself guarantee, it asserts with `REXLIB_ASSERT` and documents with
    `@pre` (see [operations](operations.md#which-arguments-it-takes)). The
    plans of `core/dispatch/` are public and throw, as
    [code style](code-style.md#errors) says.

## Adding

- **A program.** One `<operation>_program.cpp` in the operation's category
  under `programs/`, or under `em/programs/` for an EM operation. It
  registers a skeleton's builder, instantiated with its kernel factory,
  through `REXLIB_REGISTER_CPU_PROGRAM_BUILDER`. A skeleton takes run
  kernels; a kernel that computes one element takes part wrapped in
  `elementwise_element_adaptor` or `reduction_element_adaptor`. An
  elementwise operation that is a function of the values of its inputs
  writes no kernel: its `<operation>_functor` is
  [portable code](#portable-code), and its kernel is a struct that derives
  from `functor_elementwise_kernel` over that functor and adds nothing; one
  that computes an elementary function takes it through
  `elementary_kernel_factory`, which evaluates float32 and float64 in vector
  form. A
  reduction whose `<operation>_reducer` is portable code likewise derives
  its kernel from `reducer_reduction_kernel` over that reducer.
  Written or derived, the kernel of a program is declared in the anonymous
  namespace of its file: the loops instantiated over a type local to a file
  are that file's own, and a compiler inlines each into its only caller
  whatever its size. Over a type that files share they are not, and the
  kernel becomes a call per element. The kernel
  of `batched_core/` computes one batch element from the cores placed
  there, as core's `batched_core_layout_plan` places them; one that maps
  the core, or reduces it and then maps it, takes part
  wrapped in `core_map_kernel_factory` or `core_reduce_map_kernel_factory`.
  The kernel of `lookup/` is a run kernel over every element of the
  outputs, handed the start of the core of each input it looks up, as
  core's `lookup_layout_plan` places it.
  Its kernels, weights and helpers go beside it, in a directory of its own.
- **A skeleton.** A directory under `skeletons/`, or `em/skeletons/`, holding
  its program builder and everything its iteration needs. The builder
  derives from `rule_program_builder` over `cpu_program_builder`, provides
  `make_plan` and `make_program`, and takes its kernel factory, or its
  algorithm, as a template parameter. What `make_plan` decides once per
  program is a class named `<what it plans>_layout_plan`.
- **A helper.** The home that [where a helper goes](#where-a-helper-goes)
  gives it.
- **An algorithm library adaptor.** `libraries/<library>/<algorithm>/`,
  a class named `<library>_<algorithm>`. Its nested `supports` predicate
  says which element types the library computes in. A skeleton that takes
  the algorithm as a policy, as `skeletons/fourier/` takes `pocketfft_fft`
  and `skeletons/matrix_product/` takes `eigen_gemm`, defines what the
  policy provides. What the skeleton builds for a program holds by value
  what the adaptor prepared from the plan, so a library with handles has
  where to keep them. The library's headers are included only by the
  adaptor's own sources, never by a header another role includes.

## Shared between backends

What does not depend on the backend lives in core, where a plugin reaches
it: `rule_program_builder` and `make_output_core_frame` in `core/dispatch/`,
`rule_type_dispatch` in `core/operation/type_rule/`, `core_input_indices`
in `core/operation/shape_rule/`, `core_frame` in `core/layout/` and
`make_index_array` in `core/meta/`.

Code that backends share is written for any of them, not for the two that
exist. It names no backend and tests for none: what differs between
backends, such as how a function is marked for a device, is a macro or a
type that each backend's build supplies, and a backend not yet written
could supply its own.

Such code lives under `include/rexlib/backends/portable/`, installed so that
a plugin reaches it. `annotations.hpp` holds the two marks it needs:
`REXLIB_PORTABLE_FUNCTION` on a function the host and a kernel may both
call, and `REXLIB_KERNEL_ENTRY` on a kernel. Each is empty unless the build
defines it. A backend whose kernels are C++ defines both for the sources it
compiles for its device, as compile definitions; CUDA and HIP define
`__host__ __device__` and `__global__`. A backend whose kernels are not C++
(Metal, Vulkan, OpenCL) cannot include portable code, and rewrites it in its
own language.

### Portable code

The tree has the roles of a backend, for what a backend does not decide:

```
include/rexlib/backends/portable/
  annotations.hpp
  numerical/              how a single value behaves
  random/                 the Philox generator, key derivation, draws
  programs/<category>/    <operation>_functor: what an operation computes
                          for one element; <operation>_reducer: how a
                          reduction folds its elements into one; an
                          order: how a selection ranks two values; a
                          position rule: which element an index names
  em/parameters/<type>/   what a parameter type evaluates to at one point
  em/programs/<category>/ what an EM operation computes at one position,
                          or which element it reads there
```

Everything is in `namespace rexlib::portable`, and these rules hold for
all of it:

1. It is C++14 over the standard library and nothing else: a public header
   has no dependency, and an assertion would be one. A constant is
   therefore a literal, the `double` nearest to it, converted to the type
   of the element: Boost.Math, which gives the CPU backend its constants,
   is not available here, and the test of the functor holds the value in
   each type.
2. Every function carries `REXLIB_PORTABLE_FUNCTION`, on its declaration
   and on its definition.
3. A functor is a `struct` whose `operator()` is the function of the
   operation for one element: it takes the value of each input and returns
   the value of the output. It sees no storage, so no pointer, no `load`
   and no `store`, and an output may therefore be an input. An element is
   a function of three things, and each has one place:
   - The values of the inputs are the arguments.
   - The parameters of the operation are the state of the functor, in the
     types the backend computes in. Such a functor is a class template
     over that type, built from the parameters as the operation holds
     them, and derives in its constructor what every element shares, as
     `linspace_functor` derives its spacing. It is trivially copyable, so
     a device takes it by value. A functor of an operation without
     parameters is stateless.
   - The position of the element is a `std::size_t`, the last argument.
     Which position it is, along the whole output or along one axis, is
     the skeleton's to say.
4. An operation with several outputs has one functor, which returns them
   together in the operation's order, as a `std::pair` or a `std::tuple`.
   Such an operation exists because its outputs are computed at once, so
   it is never one functor per output.
5. A reduction's `<operation>_reducer` is a `struct` that says how the
   elements of one output element fold together, and leaves the order to
   the backend. It names an `accumulator_type<Output, Input>` from the
   types the output and the input are computed in, and has:
   - `lift`, the accumulator of one element: of each input's element at
     that position, in the order of the inputs, for a reduction over
     several, as `vecdot_reducer` lifts a pair into the product of the
     conjugate of the first and the second. A reducer whose result
     depends on where an element lies takes after it the element's index
     as `std::int64_t`, its linear position along the reduced axes in
     row-major order, whatever order the backend visits them in; the CPU
     hands it for `linear_index_tag`, CUDA through a counter;
   - `merge`, which folds two accumulators, each of some elements, into
     that of all of them. It is associative and commutative, exactly for
     integers and up to rounding for floating point values, and up to
     which of several NaNs it gives, so a backend may group and order the
     elements as it likes: the CPU deals consecutive elements to
     interleaved lanes. Two values that compare equal but differ are
     ordered by the reducer, as `amin_reducer` puts `-0` below `+0`. An
     operation whose result depends on the order, such as the first of
     equal minima, makes its accumulator carry what decides it, such as
     the index: `argmin_reducer` keeps the value and the index, and a tie
     goes to the smaller index, which makes its merge exact in any order;
   - `finalize`, the value of the output from the accumulator of every
     element and their count;
   - optionally `identity`, the accumulator of no elements;
   - optionally `accumulate`, which folds one more element into an
     accumulator otherwise than the `merge` of its `lift`, where that is
     cheaper: `logsumexp_reducer` takes an element's exponential in the
     type the input is computed in, where its `merge` rescales in double.
     `portable::accumulate` calls it, or merges the lift where there is
     none. A CPU kernel whose reducer has one keeps its runs serial
     (`reassociable_fold = false`) where lanes would change its results, or
     folds a run in a way of its own, as `exponential_sum_run_kernel` does
     for `logsumexp` and `softmax`.

   A fold starts from the `lift` of its first element, and the identity is
   used only by a reduction over no elements: `sum` of `-0` alone is `-0`,
   and an operation whose reducer has none, such as a minimum, rejects
   empty reductions in its shape rule.

   Reducers that differ in one choice share a class template over it and
   derive from it, so that each operation keeps its reducer's name:
   `sum_reducer` and `product_reducer` derive from `arithmetic_reducer`
   over a policy `struct` in their own header, which supplies the
   operation, `vecdot_reducer` and `dot_reducer`, which does not
   conjugate, from `arithmetic_reducer` over `sum`'s policy with a `lift`
   of its own, which hides the inherited one,
   `amin_reducer` and `amax_reducer` from `extremum_reducer`
   over an `extremum`, and `argmin_reducer` and `argmax_reducer` from
   `extremum_location_reducer` over the same. A choice that decides a
   comparison is a template argument, never a policy function that
   returns a `bool`: a device keeps such a `bool` in a register instead of
   a predicate, and pays for it in every merge.

   An operation that reduces along its axes and then maps every element
   with the result, a reduce-map, has an `<operation>_statistics_reducer`
   whose `finalize` gives the statistics of a block, a plain `struct` of
   its own such as `softmax_statistics<T>`, which a backend keeps one per
   block, and an `<operation>_map_functor` called with the elements of
   the inputs and then the statistics of their block. The accumulator of
   such a reducer depends on the type of the input alone, since there is
   no output to compute in: `softmax_statistics_reducer` derives from
   `logsumexp_reducer` and hides its `finalize`.

   A scan keeps the accumulator of every prefix of a line as an element of
   its output, and takes the reducer of the reduction it scans:
   `cumulative_sum` takes `sum_reducer`. Each stored element is read back
   as the accumulator of the elements up to it, so a reducer a scan takes
   accumulates in the type its output is computed in, and its `finalize`
   is not called.

   A selection keeps the k first elements of a line and takes an order,
   a comparison object whose `operator()` tells whether a value goes
   before another, a strict weak order on the values a type rule admits:
   `top_k` takes `larger_first`, which is `exceeds`. Two elements that tie
   go by `ranks_before`, the family's tie rule, the smaller position
   first, so the elements of a line are in a strict total order and every
   backend selects the same ones in the same order. A comparison only a
   backend's loops want, such as one without a branch, is that backend's,
   in a class derived from the order.

   A sort keeps every element of a line and takes an order too: `sort` and
   `argsort` take `smaller_first`, which is `exceeds` with its arguments
   exchanged, so a NaN goes after every number. It is stable, which is the
   same tie rule: the smaller position first.
6. The values are in the types the backend computes in, which are not its
   storage types: half precision is computed in `float`, and a complex is
   whatever complex type the backend's kernels have. Portable code
   therefore never names `std::complex`. An overload for complex values is
   selected with `is_complex_value`, the type of the parts of a complex
   `T` is `T::value_type`, and a function of a complex is called
   unqualified, as `conj(x)`, or after `using std::abs;` where a real
   value takes the same path. A complex value is built from its two
   parts, as `T(real, imag)`, and never converted from a scalar. A
   function of the standard library is called only where a device has it
   too, and compiling there does not show that it has: it is run on a
   device against the host first. `isgreater` and the other quiet
   comparisons of `<cmath>` compile in a CUDA kernel and answer false for
   every pair, so the test made of them, `exceeds_branchless`, is the
   CPU's own. `std::arg` of a real value does not compile there, so
   `angle_functor` computes it itself.
7. A functor computes with the helpers of `numerical/`, and a program may
   use the functor of another operation.
8. An operation that moves storage instead of computing with values, as
   `copy` and `fill` do, has no functor: its kernel stays the backend's
   own.
9. Integer arithmetic wraps to the element type, on every backend alike.
   The operators do not: the overflow of a signed integer is undefined,
   and so is that of an unsigned one that promotes to `int`, such as the
   product of two `uint16`. A sum, a difference or a product that may not
   fit is therefore computed with `sum_of`, `difference_of` and
   `product_of`, or in the type `to_wrapping` converts to, and its test
   holds the bounds of the 32 and 64 bit types, which the suite built with
   the sanitizers then checks. A left shift is a product: before C++20 it
   is undefined for a negative value and for one whose bits leave the
   promoted type, so it is computed in the type `to_wrapping` converts to
   as well. A division goes through `truncated_div`, `truncated_mod`,
   `floor_div` or `floor_mod`, which define it for a divisor of zero and
   for the lowest integer over minus one: the hardware of some hosts ends
   the process there.
10. The evaluator of a catalog parameter type has three parts, and portable
    code holds the second:
    - What is derived from the catalog type, once and on the host: it may
      compute in double precision, use a dependency and allocate, as
      `make_ctf_phase_coefficients` uses Boost.Math's pi. It is host code,
      in the library's `include/rexlib/em/parameters/<type>/` once a
      second backend derives it too.
    - The point form, which gives the value at one point from a small
      state: `contrast_transfer_function_2d` at a frequency. Its state is
      trivially copyable and its constructor is portable too, since a
      kernel builds it from operands, one per image.
    - The run form, which evaluates many points the way one backend's
      loops want them, as the CPU evaluates a row of the function through
      `evaluate_sine_run`. It is the backend's, and it calls the point
      form.

    Which point forms are here follows what kernels call, and it is not a
    boundary: a part moves between a backend and this tree whenever a
    program of a second backend shows where it belongs. The windows of
    `gridding_window` have their point forms here, ahead of the first
    device program that places samples one by one (`extract_slices`): a
    sample's first voxel and the weight of each of its voxels, which the
    CPU's run forms (`place`) call. `kaiser_bessel_window` is a view over a
    table that the host derives with Boost.Math's I0, the CPU's own until a
    second backend derives it; a device reads it from a table kept per
    device. The transform of a window is not here: it is evaluated on the
    host only, into the factors of `correct_gridding_3d`.

Each backend makes its kernel from a functor: on the CPU,
`functor_elementwise_kernel` loads the inputs, calls it, with the linear
index of the element last when the loop gives one, and stores what it
returns, and on CUDA `functor_element` loads, calls it, with the indices
its launchers ask for last, and stores. From a reducer, the CPU's
`reducer_reduction_kernel` seeds its accumulator with `lift`, of one
element of each input, folds each further element in with `portable::accumulate` and stores what `finalize`
gives, and so does CUDA's `reduction_kernel`, each row of a tile from
its own first element before the rows merge. The CPU's `scan_kernel`
stores the `lift` of the first element of a line, and each further
element accumulated with `portable::accumulate` into the element stored
before it. A CUDA build has to
compile portable code with `--expt-relaxed-constexpr`, without which a
kernel may not unpack a pair nor index the `std::array` of a Philox block,
and `random/` as C++17 or later: until then the indexing of a
`std::array` that is written to is not `constexpr`, which is what the flag
lets a kernel call. It also holds portable code to the rules of the device,
so that an unmarked function called from it fails the build (see
[building](building.md#the-cuda-plugin)).

The tests of portable code are host tests of the unitary suite, at the
mirrored path under `tests/unitary/src/backends/portable/` (see
[tests](tests.md)).

`random/` must derive the same keys and draw from the same bits on every
backend (see [random numbers](random-numbers.md)), which is why it is
portable code.
`default_kernel_factory`, the plans of the skeletons and what is derived
on the host from a parameter type do not depend on the backend either.
They stay in the CPU backend until a second backend implements a program
that needs them, and moving them changes the plugin surface (see
[plugins](plugins.md)). `make_ctf_phase_coefficients` is in
`include/rexlib/em/parameters/ctf_optics/` for that reason, since CUDA's
`ctf_1d` and `ctf_2d` derive the same coefficients, and
`make_gridding_correction_factors` is in
`include/rexlib/em/parameters/gridding_window/`, since CUDA's
`correct_gridding_3d` multiplies by the same factors; the transform it
evaluates is internal to the library. `make_kaiser_bessel_table` is beside
it, since CUDA's `extract_slices` reads the same window from the same
table.
`reduction_layout_plan`, the kept and the reduced
layouts of a reduction, is in `core/dispatch/` for that reason, and so is
`reduce_map_layout_plan`, which holds the `reduction_layout_plan` of a
reduction into statistics, one element per block, contiguous over the
axes kept, and the layout of the map of every element with the statistics
of its block. A backend chooses the type of the statistics; the plan only
lays them out, through the overload of `reduction_layout_plan` over
layouts, since they are no array of a numerical type. `scan_layout_plan`,
the slab and batch axes of a scan along one axis, is there too: the CPU
walks slabs of at least `REXLIB_MINIMUM_SCAN_SLAB_SIZE` elements, and a
backend that scans line by line, or a program that sorts line by line, asks
for a minimum no slab reaches.
`lookup_layout_plan`, the walk over every element of the outputs with
the inputs looked up placed at the start of their cores, is there as
well. It hands each such core over as a `strided_layout` and takes the
counters a backend asks for, as `reduction_layout_plan` does.
`batched_core_layout_plan`, the walk over the batch elements with every
operand placed at the start of its core, is there as well. It hands each
core over as its extents and strides, which the CPU makes an
`operand_core` of, and adds the index a backend asks for,
`batched_core_indexing`: none, the counter split between the batch and
the core layouts, or the position along each core axis.
`slice_insertion_layout_plan`, the operands of an insertion split into
the kept axes, the slices, the images and the shifts, each group with a
layout of its own, is there as well, and hands its cores over the same
way. It builds its frame with `batch_frame` and `make_accumulation_frame`,
which are in `src/core/layout/` with `batch_prefix` and `operand_core`:
internal to the library, not installed, and shared with the CPU, which
broadcasts its own operands with them.
`slice_matching_layout_plan`, the operands of a matching of slices split
into the kept slices, the reduced slices, the images and the shifts, with
the index of each input and of the element of a kept slice, is there as
well, and hands its cores over the same way.
`roll_layout_plan`, the `2^k` blocks a cyclic shift of `k` axes
decomposes into, each a copy that does not wrap, is there too, with the
`roll_axis_shift`s it takes. How far fftshift and ifftshift move an axis,
`portable::fftshift_shift_policy` and `portable::ifftshift_shift_policy`,
is portable code, used on the host by both backends.

An index that a kernel is handed, such as the position of an element, is a
counter: a layout from core's `make_counter_layout`, which counts some axes
of a traversal in row-major order, added to the traversal beside its
operands. The traversal reorders and merges its axes with theirs, and its
offset at an element stays the index. What a backend decides is which axes
its tags count and how its kernels read a counter: the CPU hands a kernel
that wants coordinates one counter per axis, while a CUDA kernel takes a
fixed number of operands, so it is handed a linear counter only.
