---
name: add-cuda-elementwise-program
description: Add the CUDA program of an elementwise operation whose functor is portable, with its launch table, tests and gates. Use when the CUDA plugin is to gain an elementwise operation or a category of them.
---

# Add a CUDA elementwise program

An elementwise operation whose value is a function of the values of its
inputs gets its CUDA program from its portable functor: nothing is written
for the device. Read
[cuda-conventions](../../../docs/agents/cuda-conventions.md),
[backend-layout](../../../docs/agents/backend-layout.md) and the differential
harness in [tests](../../../docs/agents/tests.md) first; `arithmetic` is the
category to copy from.

## Before writing

Each of these holds, or the operation is not one for this skill: stop and
say which fails.

- Its functor is in `include/rexlib/backends/portable/programs/<category>/`
  and the CPU program registers that functor. If the functor is still under
  `backends/cpu/`, making it portable comes first, in its own pull request.
- The functor has no state: it is default constructed in the kernel.
- The type rule of the operation has one pivot, which an operand supplies.
- The shape rule places its core axes last and its outputs' core has a
  fixed number of axes.

## The files of one operation

In `plugins/cuda/`, for an operation `<op>` of `<category>`:

1. `src/programs/<category>/<op>_launch_table.cu` and
   `src/programs/<category>/<op>_program.cpp`, as `add`'s, with the names
   changed and nothing else. List both in the `CMakeLists.txt` of the
   directory, in alphabetical order; a new category also adds its directory
   to `src/programs/CMakeLists.txt`.
2. A case in the launch table test of the category,
   `tests/unitary/src/programs/<category>/test_<category>_launch_tables.cpp`,
   that calls `check_functor_launch_table<Op, Functor>()` and checks the
   count of launchers against the count of types the rule admits, worked
   out from the rule and not from a run. A new category adds the directory
   of that test to `tests/unitary/src/programs/CMakeLists.txt`.
3. A subject in `tests/integration/src/test_<category>.cpp`: the operation,
   that same count, the inputs it defines a result for and the tolerance of
   each output. A new category copies `test_arithmetic.cpp`, whose five
   cases run over every subject.
4. The operation's name in the list of `plugins/cuda/README.md`.

## Domains and tolerances

- A domain leaves out only what the operation does not define, never what
  disagrees. Where the defined inputs are not one interval per input, give
  several sets of domains that cover them together, as integer division
  does.
- Start every tolerance exact and run the cases. Integers, booleans,
  characters and correctly rounded real operations stay exact: a
  disagreement there is a defect to report, not a tolerance to widen.
- A tolerance that is not exact is the bound of an error analysis of both
  sides, written beside it: the documented bound of a library function
  (glibc's and NVIDIA's tables), or a count of roundings. The device may
  fuse a product into a sum and the CPU does not, and the two complex
  libraries need not use the same algorithm: read both. Then measure the
  greatest distance, which `comparison_report::get_greatest_distance` gives
  for each report of a run's outcome, with a print that is not committed,
  and report it against the bound in the pull request. A measurement above
  the bound means the analysis is wrong.
- A complex result whose parts cancel is compared relative to its modulus
  (`tolerance::make_within_modulus`), any other within ULPs per part.
- A class that disagrees on the notable values, such as a NaN against an
  infinity, is reported in the pull request. It is not narrowed away.
- No bound tells `-0` from `0`. Run the notable case once with every
  tolerance exact and report the zeros whose signs differ.

## Gates

All of them pass before the pull request is shown. How to build and run is
in [building](../../../docs/agents/building.md) and
[tests](../../../docs/agents/tests.md).

1. The plugin builds with `REXLIB_CUDA_WARNINGS_AS_ERRORS=ON`. A functor
   that calls a function not marked `REXLIB_PORTABLE_FUNCTION` stops the
   build at that line: the fix is in the portable code, in the pull request
   that owns it.
2. The unit suite and the integration suite pass on a GPU, and with
   `CUDA_VISIBLE_DEVICES=` as hosted CI runs them.
3. The cases of the category compare runs for every type the rule admits
   (each ends in `CHECK( compared > 0 )`); report the count of runs.
4. `compute-sanitizer --tool memcheck` and `--tool initcheck` on the cases of
   the category report no error.
5. The address and undefined behaviour sanitizer build passes both suites.
6. The new sources compile without warnings under the newest gcc CI uses,
   not only the local one: gcc 13 and later warn where gcc 12 does not.
7. The style check passes on the changed files.

## Done

- Every operation of the batch has its two files, its launch table case and
  its subject, and the gates pass.
- The pull request says, per operation: the count of types, the count of
  runs compared, each tolerance with its analysis and the measured greatest
  distance, and whatever disagreed.
- Nothing under `skeletons/` or `loops/` changed. An operation that needs a
  change there is not an instance of the pattern: stop and say what it
  needs.
