---
name: add-cuda-reduction-program
description: Add the CUDA program of a reduction whose reducer is portable, with its launch table, tests, bound and gates. Use when the CUDA plugin is to gain a reduction such as product, amin, amax, any, all, count_nonzero, mean or vecdot.
---

# Add a CUDA reduction program

A reduction whose result is a fold of the values along some axes gets its
CUDA program from its portable reducer: nothing is written for the device.
Read
[cuda-conventions](../../../docs/agents/cuda-conventions.md),
[backend-layout](../../../docs/agents/backend-layout.md) and the
differential harness in [tests](../../../docs/agents/tests.md) first; `sum`
is the program to copy from.

## Before writing

Each of these holds, or the operation is not one for this skill: stop and
say which fails.

- Its reducer is in `include/rexlib/backends/portable/programs/reduction/`
  and the CPU program registers that reducer. If the CPU still folds with a
  helper of its own, making the reducer portable comes first, in the same
  pull request, with the CPU's bits unchanged.
- The reducer follows the contract of
  [backend-layout](../../../docs/agents/backend-layout.md#portable-code):
  an accumulator type, `lift`, `merge`, which is associative and
  commutative, `finalize`, and `identity` where the operation defines a
  reduction over no elements, and `accumulate` where folding one element
  in is cheaper than merging its lift. Without `identity` the shape rule
  rejects empty axes, or the kernel traps.
- It takes the values of its inputs, one element of each, and at most the
  linear index of an element within the reduced space after them, as
  `argmin_reducer` does.
  A reducer that needs anything else of where an element lies, such as
  its coordinates, needs another counter, which the skeleton does not
  pass: stop and say so.
- The operation has one output, its parameters are `reduction_axes`, and
  its type rule has one pivot, which an input supplies. Its shape rule is
  `reduction_shape_rule`, or a contraction of several inputs along one
  axis whose other axes broadcast, as `vecdot`'s `vector_dot_shape_rule`:
  the program is then the same, and its cases are a driver of their own,
  as `test_linalg.cpp`'s, since `reduction_subject` makes one input.

## The files of one operation

In `plugins/cuda/`, for an operation `<op>`:

1. `src/programs/reduction/<op>_launch_table.cu` and
   `src/programs/reduction/<op>_program.cpp`, as `sum`'s, with the names
   changed and nothing else, listed in alphabetical order in that
   directory's `CMakeLists.txt`. A reducer that takes the index adds
   `linear_index_tag` as the third argument of `reducer_reduction_launchers`
   in both, as `argmin`'s do.
2. A case in
   `tests/unitary/src/programs/reduction/test_reduction_launch_tables.cpp`
   that calls `check_reducer_launch_table<Reducer>(operation)`, or
   `check_reducer_launch_table<Reducer, linear_index_tag>(operation)` for a
   reducer that takes the index, and checks
   the count of launchers against the count of types the rule admits,
   worked out from the rule and not from a run.
3. A subject in `make_subjects` of `tests/integration/src/test_reduction.cpp`:
   how to make the operation along some axes, its tolerance, and that same
   count. Where the defaults do not suit the operation, the subject also
   says so: `without_empty_axes` for a reducer without `identity`,
   `with_domain` for values that keep its folds finite across layouts, and
   `with_large_domain` for large arrays whose folds are exact, or none to
   leave a type out of them. A large array's values must make every fold
   exact on both sides, or the comparison of 2^24 elements has no bound
   worth checking.
4. The operation's name in `plugins/cuda/README.md`.

## Tolerances

- Integers and booleans are exact whatever the order, as are reducers whose
  merge is exact, such as a minimum: start every tolerance exact.
- A floating point fold whose merge rounds takes a distance per element
  (`tolerance::make_within_distances`), worked out from the lines of the
  input that `measure_reduction_lines`, `measure_product_lines` or
  `measure_vecdot_lines` measures, as `make_sum_tolerance`,
  `make_mean_tolerance`, `make_product_tolerance` and
  `make_vecdot_tolerance` do, a fold's through `fold_error.hpp`: the bound of a fold in any order on each side, plus what `finalize`
  adds, and what rounding to the storage type adds. Write the analysis
  beside it, in a file of `tests/integration/src/reduction/`, with tests of
  its own in `[cpu]`. It is exact where no step can round, and infinite
  only where the order decides an overflow.
- A reducer whose accumulator is wider than the output, as `mean`'s for
  integers, or that calls a function of the mathematical library, as
  `logsumexp`'s, adds that function's documented bounds on both sides (see
  [tests](../../../docs/agents/tests.md#tolerance)); nvcc may contract a
  product into a sum where the CPU does not, which the analysis covers:
  fusing removes a rounding and adds none, so a bound that counts the
  roundings on the path of each term holds whatever nvcc fuses, as
  `vecdot_tolerance.hpp` argues, and a short line is then not exact.
- Measure the greatest distance with `comparison_report::get_greatest_distance`
  over the cases, with a print that is not committed, and check that an
  exact comparison of the floating point types fails somewhere, so that the
  bound is doing work. Report both in the pull request.

## Gates

All of them pass before the pull request is shown. How to build and run is
in [building](../../../docs/agents/building.md) and
[tests](../../../docs/agents/tests.md).

1. The plugin builds with `REXLIB_CUDA_WARNINGS_AS_ERRORS=ON`. A reducer
   that calls a function not marked `REXLIB_PORTABLE_FUNCTION` stops the
   build at that line: the fix is in the portable code.
2. The unit suite and the integration suite pass on a GPU, and with
   `CUDA_VISIBLE_DEVICES=` as hosted CI runs them.
3. The reduction cases compare runs for every type the rule admits; report
   the count of runs.
4. The conformance cases of the operation pass on the device:
   `rexlib-conformance-tests --device cuda "<op> *"`, with
   `REXLIB_PLUGINS_PATH` at the plugin as built (see
   [plugins](../../../docs/agents/plugins.md)).
5. `compute-sanitizer` with `memcheck`, `initcheck`, `racecheck` and
   `synccheck` on `[reduction]` reports no error: the tiles share memory.
6. The address and undefined behaviour sanitizer build passes both suites.
7. The new sources compile without warnings under the newest gcc CI uses.
8. The style check passes on the changed files.

## Done

- Every operation of the batch has its two files, its launch table case and
  its subject, and the gates pass.
- The pull request says, per operation: the count of types, the count of
  runs compared, each tolerance with its analysis and the measured greatest
  distance, and whatever disagreed.
- Nothing under `skeletons/` or `loops/` changed. An operation that needs a
  change there is not an instance of the pattern: stop and say what it
  needs.
