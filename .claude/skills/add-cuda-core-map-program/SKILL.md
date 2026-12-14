---
name: add-cuda-core-map-program
description: Add the CUDA program of an operation that the CPU runs as a core map, a state made once per batch element and a function of the position in the core, with its launch table, tests and gates. Use when the CUDA plugin is to gain such an operation, as ctf_1d and ctf_2d.
---

# Add a CUDA core-map program

An operation that the CPU runs through `batched_core_program_builder` with a
`core_map_kernel_factory` gets its CUDA program from the core-map skeleton:
the plugin writes the device object that builds the state of a batch
element and computes one element of the output from its position. Read
[cuda-conventions](../../../docs/agents/cuda-conventions.md) (the core-map
paragraph),
[backend-layout](../../../docs/agents/backend-layout.md) and the differential
harness in [tests](../../../docs/agents/tests.md) first; `ctf_2d` is the
program to copy from, and `translate_half_spectrum_2d` for one that reads
an input at its position.

## Before writing

Each of these holds, or the operation is not one for this skill: stop and
say which fails.

- The CPU program computes each element of output 0 from its position in
  the core and from the inputs of its batch element: a core map, whose
  factory's `make_map` reads those inputs once, or a batched-core kernel
  that gathers, as `resize_half_spectrum_2d`'s reads the row of its
  spectrum at the frequency of each row of its result, or as
  `radial_half_spectrum_2d`'s reads its profile at the shell of each
  position. The map may read an input at the position, or at another
  position of the input's core.
- What the map computes at one position is portable code, in
  `include/rexlib/backends/portable/`, and the CPU calls it. What the host
  derives from the operation's parameters is in the library, not under
  `backends/cpu/`. If either is not, moving it comes first, in its own pull
  request.
- The map is trivially copyable and trivially destructible, and
  `REXLIB_CUDA_BLOCK_SIZE` of them fit in 48 KB of shared memory.
- The core of output 0 has at most three axes and fewer than 2^32
  elements; there is one output, and any number of inputs.
- No output overlaps an input, except an output that is an input element
  for element when `make_map` does not read that input and an element
  reads it only at its own position, as `translate_half_spectrum_2d`
  multiplies its spectrum and `correct_gridding_3d` its volume. Then the
  differential test also runs it in place, through
  `make_in_place_assignments`.
- The type rule has one pivot, which an operand supplies.

## The files of one operation

In `plugins/cuda/`, for an operation `<op>`, under `src/em/programs/<category>/`
for an EM operation and `src/programs/<category>/` otherwise:

1. `<op>_launchers.hpp`, the tuple of the arguments the host derives and
   the binder table, as `ctf_2d_launchers.hpp`.
2. `<op>_launch_table.cu`: the `CoreMap` class template on the storage
   type, its constructor taking the arguments, the pointers and the cores,
   `make_map` and `operator()`, and the table built by
   `make_core_map_binder_table<TypeRule, CoreMap, Arguments>()`.
3. `<op>_program.cpp`: the class that derives the arguments, called with
   the operation and a `core_map_build_context`, and the registration of
   `core_map_program_builder<Op, <op>_launchers, <op>_arguments>`. Values
   the host derives that do not fit in the kernel's parameters, such as a
   table per axis, go to the device as a `device_table`: the class gets one
   from `find_device_table` with a key of its own that names the device
   (`context.get_ordinal()`) and everything the values depend on, normalized
   so that keys that compare equal hash alike, and hands the kernel the
   pointer `context.hold` returns. `correct_gridding_3d_program.cpp` is the
   one to copy from; its key goes beside it, with a unit test.
4. All three files in the directory's `CMakeLists.txt`, in alphabetical
   order.
5. A case in the launch table test of the category, under the mirrored
   path of `tests/unitary/src/`, that calls `check_launch_table` with the
   operation and the table, or `check_launch_table_of_inputs` when its
   inputs differ in extents, and checks the count against the types the
   rule admits, worked out from the rule.
6. A differential test under the mirrored path of
   `tests/integration/src/`, as `em/test_optics.cpp`: the layout sweep over
   odd and even cores and batches of every rank, one of four axes, an empty
   batch, large cores and batches contiguous, and the notable values; the
   parameters drawn from their documented ranges through a preparation.
7. The operation's name in `plugins/cuda/README.md`.

## Tolerance

The tolerance is the bound of an error analysis of both sides, in a file of
its own beside the test, with a unit test, as `em/ctf_tolerance.hpp`: count
the roundings each term of the result may take on either side, whichever
products nvcc or the host compiler fuses, add the documented bounds of the
library functions on both sides, and what the host's and the device's
double precision functions may round apart in the state. Make it infinite
where the order of the terms decides whether the result overflows. Measure
the greatest fraction of the bound used, with a print that is not
committed, and report it in the pull request.

Check that the cases fail on a mutated kernel: a sign error in a
frequency and a position off by one each make a case fail.

## Gates

As in the
[elementwise skill](../add-cuda-elementwise-program/SKILL.md#gates), plus:

1. `compute-sanitizer --tool racecheck` and `--tool synccheck` on the cases
   report no error: the maps in shared memory are built between two
   barriers.
2. A benchmark against `fill` of the same bytes, two runs back to back, on
   a batch of small cores, one large core and a batch-inner layout, in the
   pull request.

## Done

- The operation has its three files, its launch table case, its
  differential test and its tolerance, and the gates pass.
- Nothing under `skeletons/` or `loops/` changed. An operation that needs
  a change there, such as a second output, is not an instance of the
  pattern: stop and say what it needs.
