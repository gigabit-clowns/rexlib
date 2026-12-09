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
| `numerical/` | Element semantics: how a single value of the backend's element types behaves. Loading, storing and casting, truthiness, the arithmetic of booleans, the sign, integer powers, division and half rounding, the ordering of unordered values. Constants and special functions come from Boost.Math | Device-side counterparts |
| `random/` | The random key convention: the Philox generator, key derivation, draws | The same, drawing the same bits |
| `hardware/` | The implementation of the hardware interface: device, queue, thread pool, `functor_program` | `hardware/` |
| `dispatch/` | The backend's `program_builder` base, its registry and the registration macro | The same |
| `loops/` | What sees only layouts, pointers and a schedule: loop drivers, scheduling, strides (`strides/`), element indices (`indices/`), layout preparation (`layouts/`) | Launch geometry, grid-stride loops |
| `parameters/<type>/` | The evaluation of a catalog parameter type, mirroring `ops/parameters/` | `__device__` evaluators |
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

1. It defines how a single value behaves: `numerical/`. A constant or a
   special function is Boost.Math's, not a helper.
2. It draws or derives random bits: `random/`.
3. It evaluates a catalog parameter type: `parameters/<type>/`, as
   `em/parameters/ctf_optics/` evaluates `em::ctf_optics`.
4. Its meaning comes from one operation's definition: that program's
   directory, as `centred_ball` defines the background of
   `standardize_background`.
5. It belongs to one iteration (its plan, tuning, tiling, culling geometry,
   chunks, row views or phase conventions), or it is written in the kernel
   vocabulary of one skeleton, as `sum_fold` is a fold of the reduction
   skeleton: that skeleton's directory.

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
  random/
  hardware/
  dispatch/
  loops/          strides/  indices/  layouts/
  skeletons/      elementwise/  reduction/  reduce_map/  batched_core/
                  lookup/  fourier/  matrix_product/  roll/  scan/
                  top_selection/
  libraries/      eigen/gemm/  pocketfft/fft/
  programs/       arithmetic/  assignment/  bitwise/  compare/  complex/
                  creation/  floating_point/  fourier/  indexing/  linalg/
                  logical/  power/  random/  reduction/  rounding/
                  selection/  sorting/  trigonometric/
  em/
    parameters/   ctf_optics/  gridding_window/
    skeletons/    half_spectrum_radial/  central_slice/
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
                  spectrum/resize_half_spectrum_2d/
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
  programs/       assignment/copy/  assignment/fill/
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
     role may use it, as it uses the standard library. A Highway kernel goes
     where the rules above put the kernel. It is a run kernel, handed the
     pointers and the count of a run, and its code compiled once per target
     lives in a `.cpp` of the program's directory. No `loops/` or
     `skeletons/` header is included inside a per-target region, and the
     kernel factory resolves the target once, when the program is built.
8. Sibling skeletons may include each other's plans and functors, as long as
   the includes form no cycle. A program includes no other program's files.
9. A program is `programs/<category>/<operation>_program.cpp`. A program of
   more than one file gets a directory, `programs/<category>/<operation>/`,
   per element type translation units included. The catalog category decides
   the directory, never the skeleton the program uses. Its `CMakeLists.txt`
   adds the sources to `rexlib-cpu-programs-obj`, the component of the
   programs; the rest of the backend is `rexlib-cpu-obj`.
10. Tests and benchmarks mirror the tree. A test may include any role. A
    header with a function body has a test file of its own,
    `test_<header>.cpp`. A program has none: the functional tests of its
    operation test it.
11. A program is compiled once per element type and, for an elementwise
    one, once per combination of the strides of its operands, three to the
    power of their number. An operation of many operands widens a type in
    its function rather than through one more pivot, and a program whose
    grid is heavy gets a translation unit per element type.
12. A joint layout built without reordering walks its first axis fastest. A
    plan that wants the last axis innermost and must keep the order builds
    the layout over the axes reversed.

## Adding

- **A program.** One `<operation>_program.cpp` in the operation's category
  under `programs/`, or under `em/programs/` for an EM operation. It
  registers a skeleton's builder, instantiated with its kernel factory,
  through `REXLIB_REGISTER_CPU_PROGRAM_BUILDER`. A skeleton takes run
  kernels; a kernel that computes one element takes part wrapped in
  `elementwise_element_adaptor` or `reduction_element_adaptor`. The kernel
  of `batched_core/` computes one batch element from the cores placed
  there; one that maps the core, or reduces it and then maps it, takes part
  wrapped in `core_map_kernel_factory` or `core_reduce_map_kernel_factory`.
  The kernel of `lookup/` is a run kernel over every element of the
  outputs, handed the start of the core of each input it looks up.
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

`random/` must draw the same bits on every backend (see
[random numbers](random-numbers.md)). It, `default_kernel_factory` and the
plans of the skeletons do not depend on the backend either. They stay in the
CPU backend until a second backend implements a program that needs them,
and moving them changes the plugin surface (see [plugins](plugins.md)).
