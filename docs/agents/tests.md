# Tests

How the suites of the library, the binding and the CUDA plugin run, where a
test goes, and what the tests may depend on. How a test stands in for an
interface is in [test-doubles](test-doubles.md); the install test is in
[building](building.md).

## The library

```
ctest --test-dir build
```

`tests/unitary/`, `tests/integration/` and `tests/conformance/` are Catch2
suites. Each suite carries its name as a CTest label, so `ctest -L unitary`,
`ctest -L integration` and `ctest -L conformance` run one of them. The label is set whichever way the
cases were registered. Under CMake 3.18 each suite is a single test, since
listing the cases needs the JSON support of CMake 3.19.

The unitary suite tests one component from the inside: it sees `src/` and
embeds the objects of the library without the CPU programs, so a case of it
finds no program registered. The integration suite tests the components
together through the public headers, linked to the shared library and to
nothing else of it, and since it does not link Boost, its tests use no
Boost.Math constant. The conformance suite runs the operations of
`functional/` and `em/functional/` on a device, through the public headers
too; the integration suite keeps the plugin manager, the CPU plugin and what
only the CPU promises, under `src/backends/cpu/`, and what only shows on a device
that runs a command after its submission (see
[the deferred device](#the-deferred-device)).

The test tree mirrors the source tree. Every header that has a function with
a body, public or under `src/`, has one test file, `test_<header>.cpp` at the
mirrored path, which tests that header and no other: a feature that spans
several headers is tested in the file of each. A header of pure interfaces
has none; every interface has a mock (see [test-doubles](test-doubles.md)),
and every class that implements one has a test file. A program is the
exception, as [backend layout](backend-layout.md) says.

The portable code of `include/rexlib/backends/portable/` is tested on the
host, under `tests/unitary/src/backends/portable/`. A test of a functor
covers the types its operation admits and no other, since the functor
promises nothing about the rest. A helper or a functor that takes a complex
value is also tested with `stand_in_complex`, of `fixtures/` there: a
complex type that is not the standard library's, with which code that names
`std::complex` or qualifies a call such as `std::conj` does not compile.

A unit test that builds the program of a skeleton restricts the builder to
one element type with a support predicate, so that the test instantiates one
kernel and not one per type.

`REXLIB_REGISTER_TESTS_PER_BINARY` registers one test per executable rather
than one per case, because a memory checker pays its start-up on every test
CTest runs. Discovering each case makes it re-analyse the whole binary once per
case, which took the memcheck job past six hours.

### Writing a case

A case's name is a sentence about the behaviour it checks, such as
`"sanitize_slice should complete end values"`. Every case carries the tag of
the unit it exercises, in `snake_case`: the class or function, as in
`[strided_axis]`, `[array_<module>]` for an operation of `functional/` and
`[em_<module>]` for one of `em/functional/`. A case of the integration suite
that only the CPU passes adds the tag of that backend, `[cpu]`; a case of the
conformance suite has no backend tag, since its device is chosen when it
runs. A tag selects the cases of
one unit: `rexlib-unitary-tests "[strided_axis]"`. A name used as a filter
has its commas escaped, `\,`.

`TEST_CASE(` opens a line of its own, the name and the tag follow on an
indented line each, and `)` closes on its own line. Objects of a test are
`const` where they can be, and a blank line separates the arrangement from
the assertions.

A name in the anonymous namespace of a test never equals a parameter or a
local of a template the test instantiates: MSVC reports it as C4459, which
fails the build, and neither gcc nor clang sees it. `extent`, `index` and
`image_size` are the usual clashes.

An assertion is a `CHECK`, so that a failing case reports everything that is
wrong with it. A `REQUIRE` guards what follows it: a size or a rank before an
element is indexed, a pointer before it is dereferenced, a step of the
arrangement the rest of the case relies on. Assertions are spaced as
`CHECK( expr )`; one that does not fit on a line opens and closes on lines
of their own.

Cases that differ only by their inputs are one case with `GENERATE`, or
`GENERATE(table<...>({...}))` for inputs that go together. A generator is
identified by the line it is written on: one inside a loop yields the same
value on every iteration, so each independent input gets a `GENERATE` of its
own. Two generators produce the cartesian product of their values. Common
arrangement is a fixture class and `TEST_CASE_METHOD`, or `SECTION`s that
share the body before them.

Catch2 enters one `SECTION` of each nesting level per run. Two groups of
sibling `SECTION`s with shared code between them therefore never combine: a
run that reaches the second group entered none of the first. What a case
varies is a `GENERATE`, written before any `SECTION`.

On Windows the library and the test executables are built into one
directory, `bin/` of the build tree, unless `CMAKE_RUNTIME_OUTPUT_DIRECTORY`
is given: Windows finds a library beside the executable that loads it, and
a plugin a test loads finds `rexlib.dll` there too.

### The deferred device

The CPU runs a command before `submit` returns, so on it no array ever has a
pending command. The plugin of `tests/assets/deferred_plugin/` adds a device,
`deferred`, that does: it runs the CPU's programs over host memory, and each
command when it is first waited for, on a thread of its own. Code that does
not wait for a command, or does not declare a dependency on it, reads what the
memory held before, every time.

It runs in two ways. The conformance suite runs on it as
`rexlib-conformance-deferred`, a single test, which a memory check leaves
out. The integration cases tagged `[deferred]` check what is ordered with what,
through `deferred_fixture` of `tests/integration/src/fixtures/`, and tell
whether a command has run from its token.

A command nobody waits for never runs, so a case that is to catch a lost order
between two writes also asks for the first of them. While a command runs, the
thread that waits for it is blocked: the thread sanitizer sees an overlap only
between threads that wait on their own.

### The conformance suite

`rexlib-conformance-tests` checks that a device computes what an operation
promises, whichever device it is:

```
rexlib-conformance-tests --device <backend[:id]> [--unsupported skip|fail]
```

The device is `cpu` unless `--device` names another. Its `main`
(`tests/conformance/src/main.cpp`) loads the plugins of the search path,
`REXLIB_PLUGINS_PATH` first, opens a session on the device once, and fails
the run if it cannot. A case goes through the device as a user would: its
inputs are host arrays sent with `to_device` (`upload`), its results come
back with `to_host_copy` and are read through their layout (`download`), so a
view yields its own elements and not its storage's. `conformance_fixture` of
`src/fixtures/` gives these and the case's `context`.

An operation the device cannot build a program for is not a failure of the
device. The context's dispatcher, a `conformance_dispatcher`, asks the
program service before each dispatch and, under `--unsupported skip`, the
default, skips the case with the operation's name; under `fail` the case
fails. A type sweep skips only the types that are not supported and reports
them. Operands the operation rejects are rejected on every device and still
assert `std::invalid_argument`. A skip is an exception that Catch2 catches
only at the case, so a call that can skip is never made inside an assertion,
such as `CHECK` or `CHECK_NOTHROW`, which would report the skip as a failure.

A case names no device and branches on none. What a device cannot do shows
in what it supports, which the dispatcher asks; a value one device alone
disagrees on is declared in that device's own tests, as the CUDA plugin's
[differential cases](#elementwise-operations) do, never here.

In the tree the suite runs on the CPU with `--unsupported=fail`, since the
CPU runs every operation. That is the one argument a run of it is given:
Catch2's discovery passes every extra argument to a case as a single one, so
there is at most one, written `--option=value`.

The elementwise and reduction fixtures run each case over every layout of
its operands, contiguous, strided, reversed, offset, transposed and
broadcast, with distinct values per element and a strided output written
between guard elements, so a program that ignores a stride or an offset, or
writes beyond its output, fails there. A case lists its values; they are
spread over the elements, and its reference is applied element by element.

A plugin runs the suite on its own device with the installed executable; see
[plugins](plugins.md).

## The binding

They are Python tests against the installed package. There are no C++ tests:
the binding has no logic of its own worth testing from C++, and what it does
have is only observable from Python.

`dlpack_buffer` is tested the same way, through `rexlib.from_dlpack`.
`tests/python/ndarray/test_dlpack.py` builds a tensor by hand with `ctypes`
for it: one whose releases can be counted, and which can be what a library
does not export, such as a tensor on another device or of another version.

```
ctest --test-dir build -L python
```

In a build with the binding, `rexlib-python-install` installs the build into
a directory of the build tree, and `rexlib-python` runs pytest on
`tests/python/` against that install. `PYTEST_ADDOPTS="--cov
--cov-report=xml"` adds coverage, which `[tool.coverage]` in
`pyproject.toml` maps from the installed copy the tests import onto
`python/rexlib`. A build with `REXLIB_ENABLE_COVERAGE` adds `--cov` itself.

What the tests need is the `test` group of `pyproject.toml` (`pip install
--group test`, which `dev` includes, or `uv sync`). `uv.lock` pins every
package of the groups, those they pull in included, for every Python and
platform, with the hash of each file; CI installs from it with
`uv sync --locked`, which refuses a lockfile that no longer matches
`pyproject.toml`. Only the uv of `[tool.uv] required-version` writes it:
after a change to a group, run `uv lock`.

The dummy plugins in `tests/python/assets/` are built into a directory of the
build tree and never installed; the CTest test names that directory to
pytest in `REXLIB_PYTHON_TEST_PLUGINS_DIR`. A test that loads them is marked
`dummy_plugins`, so that every wheel, which never carries them, runs the rest
of the suite as cibuildwheel's test.

`tests/python/ndarray/test_pending_commands.py` checks what crosses the border
while a command has not run, on [the deferred device](#the-deferred-device).
The CTest test names its plugin in `REXLIB_PYTHON_TEST_DEFERRED_PLUGIN`, and
its tests are marked `dummy_plugins` too.

`tests/python/` mirrors the binding's module structure. A test goes in the
directory named after the module whose surface it exercises, not the module
it happens to call through: `tests/python/dispatch/test_active_context.py`
reaches `rexlib.zeros` to observe context resolution, and context resolution
is what it is about.
Tests for what `_binding` exposes at its top level stay at the root.

| Directory | Covers |
|---|---|
| `tests/python/` | `Version`, `PluginManager`, `ServiceCatalog`, the entry-point plugins, the type stubs |
| `tests/python/numerical/` | `NumericalType` |
| `tests/python/ndarray/` | `ArrayDescriptor`, the operators installed onto `Array`, the buffer protocol and DLPack |
| `tests/python/hardware/` | Devices, sessions, memory resources, the session pool |
| `tests/python/layout/` | `Slice` |
| `tests/python/dispatch/` | `ExecutionContext`, the active context, `rexlib.device(...)` |
| `tests/python/ops/fourier/` | `FourierNormalization` |
| `tests/python/em/functional/` | The operations of `rexlib.em` |
| `tests/python/em/ops/parameters/` | `GriddingProfile`, `GriddingWindow`, `CtfOptics` |
| `tests/python/functional/` | The operations |

There are no `__init__.py` files and no `conftest.py`. Test module names are
therefore unique across the whole tree, and a fixture belongs to the file that
uses it — several files define a `__setup_context` of their own rather than
sharing one. Keep new fixtures file-local until something actually needs to
share them.

`tests/python/CMakeLists.txt` descends into `assets/` and registers the two
CTest tests: the Python files are collected by pytest from where they are,
so moving one needs no change to CMake.

numpy is a test requirement, pinned per Python version, and every version
pinned takes and gives versioned DLPack tensors. What the binding itself does
with a versioned or a read-only tensor is tested with the hand-made one.

torch and JAX are not test requirements. A test that needs one starts with
`pytest.importorskip`, so it runs where the library is installed and is
skipped in CI.

## The CUDA plugin

```
ctest --test-dir build/cuda --output-on-failure
```

The unitary suite embeds the plugin's objects and exercises its internals,
mostly the caching allocator against mocks. A skeleton is tested there
without a device, over launchers that record what they are called with, and
the launch table of each program against the type rule of its operation
(`check_functor_launch_table`, or `check_launch_table` for a table that is
not that of a functor without parameters). The integration suite loads the
built plugin through rexlib's plugin manager, which is why the plugin is
copied beside the test executable. The labels and the registration are as
the library's. A test that needs a GPU skips itself when no CUDA capable
device is present, which is always the case in CI.

On Windows the rexlib DLL is copied beside each test executable, since nothing
else puts it on the loader's search path.

### The differential harness

`plugins/cuda/tests/integration/src/differential/` runs an operation on two
execution contexts through the public API and compares what they write: the
CPU, whose results are the library's, as the reference, and CUDA as the
subject. Nothing in it names CUDA, so a later backend is tested the same way.
It checks agreement over random values and layouts; what an operation should
compute, its edge cases and its rejections are tested against expected
values, as in the library.

A run draws the inputs once, from a seed, then gives each context bases of
its own built from the same bytes: what one side writes in place never
reaches the other. A base is larger than the view the operation sees, and
holds a sentinel where the view does not reach, so a write outside the view
shows. The reference runs first. If it throws `unsupported_operation_error`
the subject must throw it too; any other exception from the reference means
the case is written wrong, and fails it. Each output's whole base is then read
back from both sides and compared.

| Class | Is |
|---|---|
| `value_domain` | The interval an operand's values are drawn from, per component, or automatic, or its whole numbers only, or the signs -1 and 1 (`make_signs`), whose products stay exact however long; or the notable values of its type, all or those in an interval |
| `value_drawer` | Draws values of a type in a domain from a seed, distinct where the type and the domain allow; hands out the notable ones in a set order |
| `operand_placement` | A layout and a memory: the base an operand lies in and its view over it |
| `placed_operand` | A base in a context's memory, its values where the view reaches and the sentinel elsewhere |
| `tolerance` | How two outputs must agree: exactly, within a number of ULPs, within a number of epsilons of the modulus or of a magnitude the case gives, or within a distance per element that the case works out from the inputs |
| `comparison_report` | The elements of two bases that disagree under a tolerance, as a message |
| `differential_case` | An operation, its operands' types and extents, a domain per input and a tolerance per output; optionally, per input, an `input_preparation` that makes its values from those drawn, on the reference context, such as the half spectrum of a real signal for `irfft` |
| `output_placement` | Where an output lies: left to the library, in a base of its own, or on an input |
| `placement_assignment` | A placement per input of a case and an `output_placement` per output |
| `differential_run` | Runs a case under an assignment on both contexts and gives its `differential_outcome` |

`make_layout_sweep` gives the assignments a case is run under: the outputs
allocated by the library where the case lets it deduce them, every operand
contiguous on the device, every layout on one operand at a time with the
others contiguous, and every layout on every operand it applies to, in each
memory asked for. The layouts are contiguous, every other element
(`strided`), every axis reversed, the odd axes reversed (`alternating`, which
no coalescing merges), behind a leading axis (`offset`), the axes reversed
(`transposed`) and, for inputs only, broadcast along an axis. The memories are
the subject's `device` and `host` memory and, for an operation that reads
pageable memory such as `copy`, the reference's (`foreign_host`).

`make_in_place_assignments` gives the assignments under which an operation
writes where it reads: each output on an input of its type and extents, or
in a base of its own, in every combination with at least one output on an
input and no two on the same one. `divmod` of two arrays gets six: both
outputs on both inputs in either pairing, and each output alone on each
input. The output is then the input's view, and what is compared is the
input's whole base. An input placed broadcast takes no output. A case of an
elementwise operation that admits it runs these besides its sweep.

The draws are portable: `std::mt19937_64`, mapped to values and permuted by
hand, since `<random>`'s distributions and `std::shuffle` differ between
standard libraries. A seed printed by a failure reproduces it anywhere.
Integers are distinct while the domain is wide enough; reals are stratified
over the domain, one value per cell, then permuted. A domain defaults to
`[-8, 8]` for reals and, for integers, to an interval around zero, or from
zero when unsigned, at least as wide as the element count. A case narrows it
where an operation is undefined outside it, such as a converting `copy`,
which draws in the intersection of both types' ranges
(`value_domain::make_type_range`): a float out of an integer's range converts
to an undefined value on either backend.

Random values rarely meet the values where arithmetic changes regime, so a
case also runs on the notable values of its types
(`value_domain::make_notable`), which are not drawn but handed out in order
(`notable_values.hpp`): for a float both zeros and, of either sign, the
smallest subnormal and normal values, 1, the largest finite value and
infinity, then a NaN; for an integer its bounds, 0, 1 and -1; both booleans.
A part of a complex element takes both zeros, 1 and infinity of either sign
and a NaN, in every pair: the values for which C's Annex G sets the class of
a result. `make_notable_case` lays each input along an axis of its own, with
one element per notable value, so that the inputs broadcast to every
combination. It runs contiguous, since a broadcast placement keeps one value
of an input. A case intersects the notable domain with an interval to leave
out what is undefined, never what disagrees: an interval excludes the NaN,
and integer bounds are compared with it as integers, so the lowest 64 bit
integer can be left out without its neighbour in `double`.

#### Writing a differential case

A case builds a `differential_case`, its sweep and a `differential_run` with
`cuda_fixture`'s CPU context as the reference and its CUDA context as the
subject, skipping itself without a device. `check_agreement` makes one
`CHECK` per assignment, whose message names the case, the assignment, the
seed and up to eight elements that disagree, and returns how many runs compared
outputs; the case `CHECK`s that it is not zero, so that a case that only ever
meets "unsupported on both" does not pass in silence. The runs loop inside
one test case rather than one `GENERATE` value each, so that the plugin is
loaded once.

The outputs are deduced from the inputs. An operation whose rule leaves an
output's type free, or that has no inputs, such as `fill`, gives its outputs
whole, and they are never left to the library. `arange` and `linspace` are
compared so in `test_creation.cpp`, over families of sequences, each of
every count from none to 2^17: from parameters stored in several types,
which the type of the output converts, ascending and descending, across
zero, and, for a complex type, between complex ends.

The sweep is for small shapes. A strided base doubles every axis, so the
sweep of a shape of 17 axes would allocate 4^17 elements: a shape of many
elements or many axes runs under a few assignments of its own, made with
`make_uniform_assignment`. `copy` and `fill` run 2^17 elements contiguous and
strided, so that a thread of the grid takes several, and 17 alternating axes,
so that the host walks the axes past a kernel's.

The self-tests of the harness run the CPU against itself and need no GPU, so
they carry `[cpu]` and run in hosted CI.

#### Elementwise operations

The elementwise operations are all compared the same way, so their cases are
written once, in `tests/integration/src/elementwise/`, and a category's file,
`test_<category>.cpp`, only lists its subjects and calls them.

| Name | Is |
|---|---|
| `elementwise_subject` | An operation, the count of types its rule admits, the sets of domains that cover the inputs it defines a result for and the tolerance of each output for a type; and, where the inputs are not all of the type under test, as `where`'s condition, the types of the inputs for it |
| `elementwise_input_kind` | A type under test, the types of the inputs for it and one set of domains |
| `precision_tolerances` | A tolerance for each of half, single and double precision; `make_tolerances_by_precision` gives a subject its tolerances from one for the real types and one for the complex ones, any other type being exact |
| `check_agreement_across_layouts` | Every subject and admitted type over the layout sweep in both of the device's memories, on a scalar, an empty array, three axes and, with several inputs, each input in turn narrower than the others |
| `check_agreement_into_larger_outputs` | A given output larger than what the inputs broadcast to, on a sample of types; not for a subject whose outputs have core axes, as `split_key`'s, which takes no larger one |
| `check_agreement_on_large_arrays` | 2^17 elements contiguous and strided, two strided axes of 2^9 and 17 alternating axes, on a sample of types |
| `check_agreement_in_place` | Every in-place assignment; a subject with no output of the type and extents of an input has none, and passes |
| `check_agreement_on_notable_values` | Every combination of the notable values of the inputs' types inside the subject's domains, but for the types a subject sets apart |
| `check_agreement_on_excepted_notable_values` | The same, for the types each subject sets apart and no others |

An operation whose type rule has alternatives has a subject for each, as
`multiply`, whose inputs for a type are those of that alternative.

The first also `CHECK`s the count of types the rule admits against the
subject's, so a rule that gains or loses a type fails until the subject says
so. Each `CHECK`s that some run of every subject compared outputs.

Where the two sides disagree on notable values through a library the plugin
does not write, and no rule of agreement covers it, the disagreement is
declared, not left out in silence.
`elementwise_subject::except_notable_values_of` sets apart the notable
values of the types it names, with what differs in a comment beside it.
`check_agreement_on_notable_values` leaves those types out, and
`check_agreement_on_excepted_notable_values` compares them alone, in a test
case of the category tagged `[!shouldfail]`: every run on a GPU reports it
as failed as expected, with the elements that differ, and it fails once
they agree, which is when the exception goes. Every other case still
compares those types.

#### Reductions

The reductions are compared the same way as each other too, so their cases
are written once, in `tests/integration/src/reduction/`, and
`test_reduction.cpp` lists the subjects and calls them.

| Name | Is |
|---|---|
| `reduction_subject` | How to make the operation along some axes, kept or not, or never kept for an operation that has no such choice (`without_kept_axes`), or along one axis only for an operation that takes one (`along_one_axis`), the count of input types its rule admits, and the tolerance of its output for a type and the axes; and, where the defaults do not suit it, the domain of its arrays across layouts (`with_domain`), that of its large arrays per type, or none to leave a type out (`with_large_domain`), and that its shape rule rejects empty axes (`without_empty_axes`) |
| `measure_reduction_lines` | For each output element, the elements of the input it folds, measured per component: how many, the sum of the moduli and the sum of the finite ones, whether all are whole and whether any is not finite; `measure_product_lines` measures the logarithms of the product of the moduli, of those above one and of those below one, and whether a zero or a non-finite element is among them; `measure_logsumexp_lines`, the largest finite element, the sum of the exponentials relative to it and their spread below it; `list_line_elements`, each element with the line it folds into; `walk_prefix_lines`, each element with the line of the elements up to it along an axis |
| `make_sum_tolerance`, `make_mean_tolerance`, `make_product_tolerance`, `make_logsumexp_tolerance`, `make_softmax_tolerance`, `make_cumulative_sum_tolerance` | The tolerance of a sum, a mean, a product, a logarithm of a sum of exponentials, a softmax and a cumulative sum, from those lines (see [Tolerance](#tolerance)) |
| `check_reduction_across_layouts` | Every subject and admitted type on three axes, along each, along adjacent and non-adjacent pairs, along all and along none, and twice keeping the axes, over the layout sweep in both of the device's memories, drawn from the subject's domain |
| `check_reduction_over_empty_axes` | Axes without elements reduced, into some elements and into one, and arrays without elements to keep, for the subjects that admit them |
| `check_reduction_on_notable_values` | Pairs of notable values, each reduced on its own so that a NaN spoils one element only: each value with those some steps after it, all of them where they are few |
| `check_reduction_on_large_arrays` | On a sample of types: many short lines, few long ones split across a merge, a line of 2^24 elements contiguous and strided, 2^17 along a reduced axis and kept, the tiles of each kind, 17 alternating axes reduced, kept and every other one, and a reduction along the last of 18. By default the values are whole numbers, at most 2^24 over the line, so every partial sum is exact on both sides and the tolerance finds the comparison exact; a subject may give each type a domain of its own, as `product` gives signs to real floats and leaves complex types out |

The first also `CHECK`s the count of types the rule admits against the
subject's.

`softmax` is one of the subjects, though it maps every element after
reducing: its output has the extents of its input, it takes the drivers'
axis sets without keeping them, and its tolerance gives one distance per
element of the input.

`cumulative_sum` is one too, a scan: its output has the extents of its
input, it takes only the drivers' cases along one axis, and its tolerance
gives each element the distance of the sum of the elements up to it. Its
large arrays are fractions for floating point and complex types, so that
the order of the additions shows in the bits.

`vecdot`, a reduction of two operands along one axis whose other axes
broadcast, does not fit `reduction_subject`, which makes one input; its
cases are in `test_linalg.cpp`, built on the same pieces: pairs of shapes
along each axis and broadcast either way, over the layout sweep; axes
without elements; every notable value of one operand against every one of
the other, alone and in lines of two and three; and large arrays of signs.
`measure_vecdot_lines` measures the products of each output element as
`measure_reduction_lines` measures elements, and `fold_error.hpp` holds the
bound of a fold that `sum`, `mean` and `vecdot` share: the error of `k`
roundings on the path of each term, plus the roundings that may land in
the subnormal range.

#### Tolerance

An output is compared exactly unless its case says otherwise: integers,
booleans and keys always, and floats where both backends round correctly,
which are `+`, `-`, `*`, `/`, `sqrt`, `floor`, `fmod` and the conversions to
and from half precision. Exact compares bits, a NaN matching any NaN of its
type.

A case may bound the distance between floats in ULPs, per real component, and
states the reason beside it. For a function of the mathematical library the
reason is the sum of two documented bounds, since each side is within its own
of the correctly rounded result: the CPU's, which is Highway's for the
functions it [evaluates in vector form](performance.md#elementary-functions)
and glibc's for the others, from its table of known errors for x86_64
(`sysdeps/x86_64/fpu/libm-test-ulps`, of the version CI runs), and NVIDIA's,
from the table of the CUDA programming guide (Floating-Point Computation). Half
precision is computed in single precision on both sides and rounded once, so
such a function is within 1 ULP there. A bound is never widened until a case
passes. A bound of 0 ULP is not exact: `-0` and `0` are 0 ULP apart. An
infinity is the value after the largest finite one, as in the encoding and in
the rule for overflow, so a result within its bound of the largest finite value
may be infinite on one side; when exact, an infinity agrees only with itself.
Outside the view the bases are compared exactly whatever the tolerance.

Under a bound of either kind, two complex elements with a NaN part beside an
infinite one agree whatever the sign of the infinity. C's Annex G counts
such an element as an infinity whatever its other part, and for several
functions it leaves that sign unspecified (`csinh(inf + inf i)` is
`±inf + nan i`), so two conforming libraries differ in it.

A bound may leave the special values unspecified
(`tolerance::with_unspecified_special_values`): in the view, a zero agrees
with a zero of either sign, and two floating point elements that each have
a part that is not finite agree, whatever those parts are. It is for an
operation whose reference gives them by the path it takes, and the case
says which: the CPU's matrix products start a sum from zero or from its
first term, and multiply complex elements as Annex G does or by the plain
formula, by the size and the strides Eigen sees
(`make_matrix_product_tolerance`).

A bound per component cannot hold where a component cancels: the real part
of a complex product is a difference of two products, and when they nearly
cancel, two correct implementations share none of its digits. Such an
output takes `tolerance::make_within_modulus(n)`: the modulus of the
difference of the two elements is at most `n` epsilons of the modulus of the
reference's, which is how the error of such a formula is bounded. The
modulus is taken as at least the smallest normal value, so the bound stays
an absolute one among subnormal results, and it is computed scaled, so it
does not overflow near the largest finite value. An element with a part
that is not finite has no such distance: its parts agree as within 0 ULP.
Like a bound in ULPs, it does not tell `-0` from `0`: only an exact
comparison does.

Nor does a bound relative to the result hold for a sum whose terms cancel
where the two sides round it differently. A sample of `arange` or of
`linspace` is a start plus a multiple of a spacing, which the device
computes as one fused operation and the CPU as a product and a sum: the two
differ by a rounding of the product however small the sum is. In double
precision the middle sample of `linspace(-1, 1, 7)` is 0 on the CPU and
-2^-54 on the device. Such an output takes
`tolerance::make_within_magnitude(n, magnitude)`: the modulus of the
difference is at most `n` epsilons of a magnitude the case gives, the
largest its terms reach, whatever the result is. Elements with a part that
is not finite, and integers, agree as under a bound relative to the
modulus.

A function of a complex value takes a bound relative to the modulus, from
two sources of the same kind as those of a real one. On the device it is
libcu++'s, of the plugin's own [CCCL](dependencies.md#the-cuda-plugin),
whose documentation gives no bound: the greatest error NVIDIA found for each
part is in the pull request of NVIDIA/cccl that wrote the function. glibc's
is in its table of known errors. An ULP of a part is at most an epsilon of
it in proportion, so the sum of both for the worse part bounds the
difference in epsilons of the modulus. The bounds are those of the pinned
CCCL, so an update of it is merged only after the cases ran on a GPU.

A reduction's error depends on the values it folds, so its bound is given
per element: `tolerance::make_within_distances(f)`, where `f` takes the
inputs as the operation took them and returns the greatest difference
allowed to each output element. It bounds each component of a floating
point element; a component that is not finite on either side agrees as
within 0 ULP, a distance of 0 compares bits, and an infinite one lets the
element be anything. The bound of a sum is twice that of a fold of its
terms in any order, `2·γ(n−1)·Σ|x|` with `γ(k) = k·u / (1 − k·u)` and `u`
the unit roundoff of the accumulator, plus for half precision the rounding
of each side's single precision sum; it is 0 where every term is whole and
the accumulator holds their sum of moduli exactly, so that no partial sum
rounds, and infinite where the order decides whether the sum overflows.
A real line of at most two elements is exact, folded by one correctly
rounded operation on either side. A mean adds to the sum's bound, divided
by `n`, the rounding of the division. A product of real factors is within
`2·γ(n−1)·|P|`, and a complex one, each of whose multiplications is within
`√5·u` in modulus, within `2·((1 + √5·u)^(n−1) − 1)·Π|z|` per part, plus
what a part that underflows adds; a product is infinite where a partial
product in some order may leave the normal range, which the moduli above
and below one bound. A logarithm of a sum of exponentials is bounded from
`L = Σ exp(x − M)` and its spread `Σ exp(x − M)·(M − x)`: each term
carries the error of its exponential and of the difference it is taken
of, which grows with its distance below the largest element `M`, and of
its rescalings and additions in double; the result then adds `log1p`'s
error and the roundings in the compute type, which leave a result near
zero, where `M` and the logarithm cancel, with an absolute bound. A
softmax `exp(x − M) / L` adds to the error of `L`, and its conversion to
the compute type, those of the difference `x − M`, which grows with the
distance below `M`, of the exponential and of the division, relative to
the result, and among subnormal results an absolute one; an element that
is a NaN, 0 or 1 on both sides is exact. A cumulative sum is bounded at
each element as a sum of the `k + 1` elements up to it, each side a tree of
merges over exactly those, `2·γ(k)·Σ|x|`; in half precision, where the CPU
rounds every partial sum to half precision and its own bound soon means
nothing, the CPU's distance from the exact prefix is measured by repeating
its additions, in single precision rounded to half, and the device's
`γ(k)·Σ|x|` and one rounding to half are added to it. `sum_tolerance.hpp`,
`product_tolerance.hpp`, `logsumexp_tolerance.hpp`,
`softmax_tolerance.hpp` and `cumulative_sum_tolerance.hpp` hold the
analyses. Reducers whose merge is
exact, as a minimum, and those of integers or booleans, compare exactly.

`n` comes from the error analysis of the formula on both sides, written
beside the bound with its sources, and is then checked against a
measurement: `comparison_report::get_greatest_distance` tells how much of a
bound the results use. A measurement never sets `n`; one above the analysis
means the analysis, or an implementation, is wrong.

This differs from the relative tolerance of the library's tests
(`verb_type_sweep.hpp`) because they compare with a value worked out by hand,
in which the rounding of the computation is unknown, while the harness
compares two implementations of the same arithmetic, whose rounding can be
bounded.
