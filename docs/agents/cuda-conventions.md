# CUDA conventions

What the code of the CUDA plugin, under `plugins/cuda/`, follows beyond
[code-style](code-style.md) and [naming](naming.md): everything in
`namespace rexlib::cuda`, and C++17, required rather than preferred, in a
`.cpp` and a `.cu` alike (see [building](building.md#the-cuda-plugin)).

A `.cu` holds kernels and what launches them; host code with logic of its own
lives in a `.cpp`, where the coverage build measures it.

A class that implements one of rexlib's interfaces is named
`<qualifier>_<interface>`, as in rexlib, the qualifier saying which one it is:
`cuda_device`, `cuda_command_queue`, `cuda_device_backend` and `cuda_buffer`
implement `device`, `command_queue`, `device_backend` and `buffer`, while
`pinned_memory_resource`, `caching_memory_allocator` and `stream_timeline` are
named after the memory or the mechanism behind them. Its files carry the same
name. The name stands on its own: `namespace rexlib::cuda` keeps the plugin's
symbols apart from those of other backends, and is never what tells an
implementation from its interface, so inside it a plain `device` is rexlib's.

A program of the plugin is a `stream_program`. Its `launch` issues its work
on the stream of the `launch_context` it is handed, with the device of that
stream current, and returns without waiting for it. What a launch is sized
by, such as the number of multiprocessors, comes from the context's
`device_profile`, which each device asks the driver for once and shares with
its queues.

A builder derives from `cuda_program_builder`, through core's
`rule_program_builder`, and registers itself with
`REXLIB_REGISTER_CUDA_PROGRAM_BUILDER` from `dispatch/`. The base is
suitable for a CUDA queue whose device reaches every operand: its own
memory, or page locked memory across the bus, as `reach_memory` tells. A
program that cannot work on memory reached across the bus narrows that in a
base of its own.

The builder resolves the element types in a `.cpp` and picks a launcher from
a launch table: an array of plain function pointers that a header declares
and a `.cu` defines, indexed by what the builder worked out, such as the size
of the element. The launcher is what instantiates the kernels. A kernel walks
a `flat_layout`, extents and per operand an offset and strides in bytes,
through `launch_elementwise` in `loops/`: a grid-stride loop over a linear
index, the linear path for at most one axis after coalescing and the strided
path otherwise, sized by `make_launch_geometry` from the `device_profile`.
`kernel_layout` splits a joint layout into the innermost
`REXLIB_CUDA_MAX_KERNEL_RANK` axes, which a kernel walks, and the rest, which
the host walks one launch per position. Nothing is launched for no elements.
The functor and the layout are the parameters of the kernel, and
`launch_elementwise` asserts that they fit in the 4 KB every architecture
takes.

An elementwise program is the builder of `skeletons/elementwise/`,
`elementwise_program_builder<Op, Launchers>`, registered for its operation.
It plans as the CPU's does: every input placed in the frame of the outputs
by the shape rule, then one `kernel_layout` over the outputs, the inputs and
the indices. `Launchers` is any type whose static `get()` returns a table
with one entry per element type of the pivot of the operation's type rule,
null where the rule does not admit the type, and whose `indexing_type` names
the indices its kernels take. The rule must have one pivot, supplied by an
operand, or be a `type_rule_alternatives` of rules of one such pivot each,
as that of `multiply`: the table then holds the entries of each alternative
after those of the one before it, and `pivot_type_index` finds the entry of
the operands. An output may be an input, element for element; operands that
overlap in any other way give undefined results, as on the CPU, and nothing
checks for it.

A kernel whose result depends on where an element lies is handed indices as
operands of the layout, after the inputs: a counter of core's
`make_counter_layout`, whose elements are one byte apart from offset zero,
so that the offset of an element is its index. A kernel then reads an index
as it reads an offset, and the layout reorders, reverses and merges the axes
of an index as those of any operand.
`indexing_type` is a tag of `loops/element_index_tags.hpp`: `no_index_tag`,
or `core_index_tag`, the position of an element along the core axes of the
outputs in row-major order, the same at every position of the axes before
them.

An operation that is a function of the values of its inputs writes no kernel
and no table. Its `<operation>_functor` is
[portable code](backend-layout.md#portable-code), and its program is two
files in `programs/<category>/`:

```cpp
// <operation>_launch_table.cu
#include "../../skeletons/elementwise/functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/arithmetic/add_functor.hpp>
#include <rexlib/ops/arithmetic/add_operation.hpp>

template struct rexlib::cuda::functor_elementwise_launchers<
	rexlib::ops::add_operation,
	rexlib::portable::add_functor
>;
```

```cpp
// <operation>_program.cpp, in namespace rexlib::cuda
REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	add,
	elementwise_program_builder<
		ops::add_operation,
		functor_elementwise_launchers<ops::add_operation, portable::add_functor>
	>
);
```

`functor_elementwise_launchers<Op, Functor>` is declared in a header a `.cpp`
includes and defined in `functor_elementwise_launch.hpp`, which only a `.cu`
does. The explicit instantiation in the `.cu` is the one definition the
builder links to: the operation and the functor are part of the symbol, so
the two files cannot disagree, and a program without its `.cu` does not
link. The table is built at compile time from the type rule of the
operation, so no program restates the types it takes, and `get()` returns a
`static constexpr` table, so nothing is initialized at load. The kernel of
each type is `functor_element`: it loads every input in its compute type,
calls the functor with them and then with each index, as a `std::size_t`,
and stores what it returns, one value per output for a pair or a tuple. The
indexing is the third argument of `functor_elementwise_launchers`, as in
`split_key`'s, which takes `core_index_tag`. A kernel that is neither a
function of the values of its inputs nor of their indices brings a
`Launchers` of its own.

A functor that holds parameters of its operation, such as the start and the
step of `arange`, is a template on the compute type, and is made once, when
the program is built:

```cpp
// arange_launch_table.cu
#include "../../skeletons/elementwise/parametric_functor_elementwise_launch.hpp"

#include <rexlib/backends/portable/programs/creation/arange_functor.hpp>
#include <rexlib/ops/creation/arange_operation.hpp>

template struct rexlib::cuda::parametric_functor_elementwise_launchers<
	rexlib::ops::arange_operation,
	rexlib::portable::arange_functor,
	rexlib::cuda::core_index_tag,
	rexlib::scalar_value,
	rexlib::scalar_value
>;
```

The types after the indexing are those of the arguments of the functor's
constructor. The table of `parametric_functor_elementwise_launchers` holds a
binder per type instead of a launcher: a function that takes the arguments
as a tuple, makes the functor of the compute type of the pivot from them and
returns the launcher that carries it, a `std::function`, which is what an
`elementwise_program` holds. A `scalar_value` among the arguments is
converted to the compute type, which throws `std::bad_cast` from `build`
when the value has no such conversion; any other argument is passed as it
is. The functor is made in the `.cu` because only there is the compute type
of a complex element seen (`numerical/functor_argument.hpp`). The `.cpp`
says how the arguments are read from the operation, in a class that is the
third argument of the builder:

```cpp
// arange_program.cpp, in an anonymous namespace of rexlib::cuda
struct arange_functor_arguments
{
	std::tuple<scalar_value, scalar_value> operator()(
		const ops::arange_operation &operation
	) const
	{
		return std::make_tuple(operation.get_start(), operation.get_step());
	}
};
```

A kernel sees an element through `numerical/`: half precision as its bits,
a complex value as its two components, both laid out as on the host, and it
computes in `float` and `::cuda::std::complex`, that of the plugin's own
[CCCL](dependencies.md#the-cuda-plugin) under every toolkit. `convert`
converts as the CPU's `cast` does, so both backends give the same bits; a
floating point value out of the range of an integer it converts to is
undefined on both.

Host memory that the device does not reach, such as the CPU's, is reached
through host steps: work that `enqueue_host_step` has the host do at a point
of the stream, after what was issued before and before what is issued after.
A host step runs on a thread of the driver, so it calls no CUDA function,
cannot fail, and holds raw pointers rather than buffers, whose destruction
could call into CUDA or need another thread. Its pointers into memory the
backend did not allocate stay valid because the queue finishes a command
that holds such a buffer before its `submit` returns. If the stream fails
before a step, the step never runs and its work is never freed. The driver
orders a step before the waits that pass it where the thread sanitizer does
not look, so every wait of the host for CUDA work calls
`observe_finished_host_steps` once it returns, and the sanitizer still sees
a read of a step's memory that no wait orders.

`copy` builds on `cuda_transfer_program_builder`, which also accepts host
memory out of the device's reach. Its plan picks one of three ways: the
driver's copy for dense operands of one type, wherever they are; a host
step between host memory of one type; and otherwise the copy kernel, which
converts, with a side out of the device's reach staged whole in page
locked scratch by a host step. Copies between two devices are not
supported, nor are operands that overlap other than exactly.

A reduction program is the builder of `skeletons/reduction/`,
`reduction_program_builder<Op, Launchers, Space>`. It plans with core's
`reduction_layout_plan`, the CPU's too: a kept layout over the inputs and
the output and a reduced layout over the inputs, each a `kernel_layout`.
When `Launchers::indexing_type` is `linear_index_tag`, the reduced layout
also holds, after the inputs, the counter of every reduced axis
(`make_reduction_counter`), whose elements are one byte apart: its offset
is the index of the element, and a host launch's offset carries the axes
the host walks.
`reduction_plan` then plans the passes. A pass is a grid-stride loop over
whole work items, each a chunk of the reduced elements of one tile of kept
elements, so what each thread folds is fixed by the plan, never by the grid
the device allows, and a result is the same on every run. A tile is lanes,
one per kept element, by rows: the rows of a lane fold every `rows`-th
element of the chunk from their own, each seeded with its first, and then
merge. The rows go first, as adjacent threads merged by CUB's warp or block
reduction, where the reduced axis lies closer in memory than the kept one;
otherwise the lanes go first, as many as the kept elements rounded up to a
power of two, and the rows of a lane merge through shared memory in a tree
of fixed shape. Either way adjacent threads read adjacent elements. A run
longer than one chunk per thread allows splits into chunks whose
accumulators go to device scratch, one slot per kept element and chunk,
and a second pass merges them: the constants of `config.hpp` are such that
one merging pass is always enough, which static assertions in the plan
hold. Reduced axes past a kernel's are walked by the host, each launch
merging into the same slots. A reduction over no elements stores the
reducer's identity; no kept element launches nothing.

The kernel computes what the operation's portable reducer says (see
[backend-layout](backend-layout.md#portable-code)): it lifts the first
element of each row, one of each input, folds each one after it in through
`portable::accumulate`, merges the rows, and finalizes with the count of
elements folded, in the compute types of the operands. A reducer that is
handed an index takes it after the element, and keeps it in its
accumulator through every merge, as `argmin_reducer` does: the merges of
a tile and of scratch need nothing more. A reducer's
accumulator may be a `struct`, as `logsumexp_reducer`'s is, which CUB and
scratch take as they take any trivially copyable type. `Launchers` gives one entry per element type of the
pivot, a `reduction_launcher`: the launch, and the size and alignment of the
accumulator, which the program sizes its scratch with, since the builder
plans before it knows the type. A reduction of a portable reducer writes no
kernel, as an elementwise operation of a portable functor does not. nvcc
may contract a product into the addition that takes it, where the CPU
rounds the product and then the sum: `vecdot` fuses each complex product,
and its bound counts the roundings on the path of each term, so it holds
whatever nvcc fuses (see `vecdot_tolerance.hpp`). A program
of a portable reducer is two files, whatever the number of inputs:

```cpp
// sum_launch_table.cu
#include "../../skeletons/reduction/reducer_reduction_launch.hpp"

#include <rexlib/backends/portable/programs/reduction/sum_reducer.hpp>
#include <rexlib/ops/reduction/sum_operation.hpp>

template struct rexlib::cuda::reducer_reduction_launchers<
	rexlib::ops::sum_operation,
	rexlib::portable::sum_reducer
>;
```

```cpp
// sum_program.cpp, in namespace rexlib::cuda
REXLIB_REGISTER_CUDA_PROGRAM_BUILDER(
	sum,
	reduction_program_builder<
		ops::sum_operation,
		reducer_reduction_launchers<ops::sum_operation, portable::sum_reducer>
	>
);
```

A reducer that is handed the index names `linear_index_tag` as the third
argument of `reducer_reduction_launchers` in both files, as `argmin`'s do.

A product that contracts the cores of its inputs is a reduction too: the
third parameter of `reduction_program_builder`, `Space`, says how the
builder lays the operation out. `named_reduction_space`, the default,
reduces the axes the operation names. `core_contraction_space` reduces the
core axes of the inputs that the output lacks, through core's
`core_contraction`: each input becomes a view over every axis, the batch
of the output, then its core and then the contracted axes, with a stride
of 0 along the axes it lacks. So `matmul` reduces `left[..., i, 1, k]`
against `right[..., 1, j, k]` along k, with `portable::dot_reducer`, as
`matvec` does; `vecmat` conjugates its first operand with
`portable::vecdot_reducer`. The last parameter of
`reducer_reduction_launchers` is a predicate over the native type of the
pivot, `rule_always_supported` by default: a type it rejects has no
launcher, so the operation is unsupported for it, as
`matrix_product_support` leaves out the halves, which the CPU's products
do not take. The predicate goes in both files.

A reduce-map program, an operation that reduces along its axes and then
maps every element with the result, is the builder of
`skeletons/reduce_map/`, `reduce_map_program_builder<Op, Launchers>`. It
plans with core's `reduce_map_layout_plan`, the CPU's too, and runs two
launches in stream order: the passes of a reduction, planned and run as
any other (`reduction_plan`, `run_reduction_passes`), whose output is the
statistics of every block in device scratch, and then the elementwise
kernel over the map's layout of the outputs, the inputs and the
statistics, which does not advance along the reduced axes. Stream order
lets an output be an input, as on the CPU. A `reduce_map_launcher` holds
the launcher of each launch and the size and alignment of the statistics,
the type the reducer's `finalize` gives, which the builder plans the map
and the scratch with once it knows the element types. The scratch is the
statistics, then the accumulators of a reduction split into chunks; without
blocks nothing is launched. `reducer_map_launchers<Op, Reducer, MapFunctor>`
makes both from the operation's portable statistics reducer and map functor
(see [backend-layout](backend-layout.md#portable-code)), so `softmax`, like
a reduction, is a launch table and a program:

```cpp
// softmax_launch_table.cu
#include "../../skeletons/reduce_map/reducer_map_launch.hpp"

template struct rexlib::cuda::reducer_map_launchers<
	rexlib::ops::softmax_operation,
	rexlib::portable::softmax_statistics_reducer,
	rexlib::portable::softmax_map_functor
>;
```

A scan program, an operation that keeps the accumulator of every prefix of
a line along one axis, is the builder of `skeletons/scan/`,
`scan_program_builder<Op, Launchers>`. It plans with core's
`scan_layout_plan`, the CPU's too, asking for a minimum slab no slab
reaches, so that the plan goes line by line, and `scan_plan` makes one
`kernel_layout` of the lines over the output and the input, and the
stride of each along the axis. Each pass takes its `flat_layout` from that
one layout with the operands in the order its kernel reads them, the input
first for a reduction, the output first for a scan, so that the lines of
every pass are visited in the same order. The rows go first where the axis
lies closer in memory than the lines, the lanes otherwise, as for a
reduction. A line within one chunk per thread is scanned in one pass. A
longer one takes three, in stream order and over device scratch, one slot
per line and chunk: a reduction pass, through the operation's reduction
launcher, leaves the accumulator of every chunk; a scan of those
accumulators in place, rows first, makes each the accumulator of its line
up to the end of its chunk; and a scan of every chunk starts from the slot
of the chunk before it. The last pass keeps the chunks of the first, and
takes one thread per line where the lanes go first.

A tile of a scan is scanned by one thread in order, by `cub::WarpScan`, or
by `cub::BlockScan` with `BLOCK_SCAN_WARP_SCANS`, each named so that the
order of the merges is CUB's fixed one. Rows past the end of a line hold a
copy of an element of the tile and come after every valid row, so each
element of a line is a tree of merges over exactly the elements up to it,
the identity merged into none, and the next tile merges the last element
of this one before its own. How a line is cut, like a reduction's, depends
on the extents, the strides and the constants of `config.hpp` alone, so a
result is the same on every run; it may differ with the layout. Each thread
reads an element before it writes its result, so an output may be its
input. The reducer's accumulator is the compute type of the output, which
a static assertion holds, since every accumulator is stored as an element
of the output (see [backend-layout](backend-layout.md#portable-code)). A
`scan_launcher` holds the launcher of the reduction and the scan's launch;
`reducer_scan_launchers<Op, Reducer>` makes both, so `cumulative_sum` is a
launch table and a program:

```cpp
// cumulative_sum_launch_table.cu
#include "../../skeletons/scan/reducer_scan_launch.hpp"

template struct rexlib::cuda::reducer_scan_launchers<
	rexlib::ops::cumulative_sum_operation,
	rexlib::portable::sum_reducer
>;
```

A selection program, an operation that keeps the k first elements of a
line along one axis and their positions, is the builder of
`skeletons/top_selection/`, `top_selection_program_builder<Op, Launchers>`.
It plans with core's `scan_layout_plan`, line by line, and
`top_selection_plan` makes one `kernel_layout` of the lines over the
values, the indices and the source, and the stride of each along the axis.
The order of the operation and `portable::ranks_before`, the family's tie
rule, rank the elements of a line in a strict total order, so the k first
are unique and so is their order. Any exact algorithm then gives the CPU's
bits, whatever order the work is done in. Every comparison takes the
position, and values are copied in their storage type, never through
their compute type. So the plan may depend on the device: the program's
builder plans it once it has the queue. It takes one of three regimes,
from the length n and k alone:

| Regime | When | How |
|---|---|---|
| warp | n ≤ `REXLIB_CUDA_TOP_SELECTION_WARP_LENGTH` | One warp a line sorts it in registers with `cub::WarpMergeSort`, empty slots last, and writes the first k. |
| block | k ≤ `REXLIB_CUDA_TOP_SELECTION_MAX_KEPT` | A block a partition keeps a sorted run in shared memory; candidates that rank before its worst wait after it, and `cub::BlockMergeSort` merges them in when no more fit. The runs of the partitions go to scratch, and passes over them merge them until one partition remains. |
| sort | otherwise | Every element is staged as an entry `{line, position, value}`, `cub::DeviceMergeSort` sorts them by line and then by the selection's order, and the first k of each line are written out. Lines are taken in groups whose entries fit `REXLIB_CUDA_TOP_SELECTION_MAX_SORT_BYTES`. |

A partition of the block regime holds at least
`max(REXLIB_CUDA_TOP_SELECTION_MIN_PARTITION,
REXLIB_CUDA_TOP_SELECTION_KEPT_RATIO · k)` candidates, so each merge pass
cuts the candidates of a line by `REXLIB_CUDA_TOP_SELECTION_KEPT_RATIO` or
more. A block holds `REXLIB_CUDA_TOP_SELECTION_SMALL_RUN_CAPACITY`
entries where a tile still fits after the k it keeps, and
`REXLIB_CUDA_TOP_SELECTION_RUN_CAPACITY` otherwise, since a merge costs
what it holds. A pass cuts its lines into no more partitions, all lines together,
than one wave of the block kernel on the device: its multiprocessors
times `REXLIB_CUDA_TOP_SELECTION_BLOCKS_PER_MULTIPROCESSOR`, which the
kernel's launch bounds guarantee, since every partition merges at least
twice. The passes alternate between two pairs of scratch arrays, values and
positions, so a pass never reads what it writes. An
order is a portable comparison object, default constructible, such as
`portable::larger_first`; `order_top_selection_launchers<Op, Order>` makes
the launches of every type the rule admits, so `top_k` is a launch table
and a program:

```cpp
// top_k_launch_table.cu
#include "../../skeletons/top_selection/order_top_selection_launch.hpp"

template struct rexlib::cuda::order_top_selection_launchers<
	rexlib::ops::top_k_operation,
	rexlib::portable::larger_first
>;
```

Its differential case compares the values and the indices exactly, and a
second check compares the raw bytes of the values with the CPU's, since the
harness counts any two NaNs as equal.

A lookup program, an operation that computes every element of its
outputs from the cores of some of its inputs, is the builder of
`skeletons/lookup/`, `lookup_program_builder<Op, Launchers>`. It plans
with core's `lookup_layout_plan`, the CPU's too, and `lookup_plan` makes
one `kernel_layout` over the outputs, the inputs and the indices, an input
it looks up placed at the first element of its core, and a `device_core`
(`loops/device_core.hpp`) for every input: the extents of its core and its
strides in bytes, at most `REXLIB_CUDA_MAX_CORE_RANK` axes, none for an
input that carries the core of the outputs. A thread computes one element, as in an
elementwise program, in the order of memory of the outputs whatever the
axis of a core, and the program is an `elementwise_program` whose launcher
carries the cores. `Launchers` is as for an elementwise program, its
entries `lookup_launcher`s, which take the cores after the inputs; its
`indexing_type` is `no_index_tag`, or `core_index_tag`, for which the
plan asks for the counter of the core axes of the frame.

An index the operation reads is defined for every value, so no kernel has
an index out of range to report: `take_along_axis` takes the position
`portable::along_axis_position` names, which counts an index below zero
from the end and takes the nearest end for one still outside the line.
Its kernels copy the element as a word of its size, as `copy` between
equal types does, so the bits are kept and types of one size share a
kernel; its launch table is its own, `take_along_axis_launchers`, and its
differential case compares exactly, with a second check of the raw bytes
at the extreme indices.

A batched-core program, an operation that computes the core of its
outputs from the cores of its inputs once per batch element, is the
builder of `skeletons/batched_core/`,
`batched_core_program_builder<Op, Launchers>`. It plans with core's
`batched_core_layout_plan`, the CPU's too, without an index, and
`batched_core_plan` makes one `kernel_layout` over the batch axes of the
outputs and the inputs, each placed at the first element of its core, and
a `device_core` for every operand, an input that carries the core of the
outputs having the core axes of the frame. A thread computes one batch
element, and the program is an `elementwise_program` over the batch
elements whose launcher carries the cores; `Launchers` gives one
`batched_core_launcher` per element type of the pivot, which takes the
cores of the outputs and of the inputs after the inputs. A kernel reads
the cores of its batch element before it writes any, so an output may be
an input that carries the core of the outputs, exactly, as on the CPU,
where a lookup kernel, which computes one element of an output, may not.
`cross` is its first program: a thread reads both vectors, takes their
product by `portable::cross_functor`, the CPU kernel's too, and writes
the three components. Its differential case bounds each component as a
contraction of two pairs, by `measure_vecdot_distance` (see
`tests/integration/src/linalg/cross_tolerance.hpp`), and runs it with the
result written over either input.

A core-map program, an operation whose batch element computes each
element of its output core from its position in the core and from a state
made once per batch element, is the builder of `skeletons/core_map/`,
`core_map_program_builder<Op, Launchers, Arguments>`, the CPU's
`core_map_kernel_factory`. It plans as a batched-core program does, by
`make_batched_core_layout_plan`, and `core_map_plan` adds a `core_walk`,
the axes of the core of output 0 longer than one, innermost in memory
first, whose position a thread decodes from a 32 bit index, and a
`core_map_schedule`, which picks one of two regimes:

- tiles, the default: a work item is `rows` batch elements by a span of
  the core, at most `REXLIB_CUDA_CORE_MAP_ITEM_SIZE` elements, the whole
  core for a small one; a block takes a contiguous range of items, builds
  the maps of their batch elements in shared memory, a thread each, between
  two barriers when the batch element changes, and spreads the elements of
  the item over its threads;
- batch inner, when a batch axis lies closer in memory than the innermost
  core axis of output 0: a thread takes a batch element and a chunk of
  `REXLIB_CUDA_CORE_MAP_CHUNK` core positions, the batch element fastest
  across threads so that stores coalesce, and builds its own map.

`Arguments` derives what the kernel takes, a tuple, from the operation and
a `core_map_build_context`: the plan, with the cores, the device and the
program cache. What the host derives that the kernel's parameters cannot
carry goes to the device as a `device_table` (`hardware/`), found or made
by `find_device_table` (`dispatch/`) under a key that names the device, and
handed to the kernel as the pointer `context.hold` returns; the program
holds the tables and records each launch's read of them. `Arguments` and
`Launchers` gives one binder per element type of the pivot, which takes
those arguments and returns the launcher of its `CoreMap`, the device
object made by `bind_core_map` from the arguments, the pointers and the
cores. Its `make_map(offsets)` builds the map of the batch element whose
operands start at those byte offsets, a trivially copyable and trivially
destructible type, since shared memory holds it as raw storage, and its
`operator()(map, position)` computes and stores one element. A position is
32 bit, decoded by the `fast_divisor` of each step of the walk, a
multiplication and a shift, and a map converts it to floating point from a
32 bit integer: the A500 converts a 64 bit integer at its double precision
rate, and a decode that divided per element held the first `ctf_2d` to
20 GB/s. No output may
overlap an input: another block may build the map of a batch element after
a block wrote it. The exception is an output that is an input element for
element, when `make_map` does not read that input and each element reads
it only at its own position, as `translate_half_spectrum_2d` and
`correct_gridding_3d` do. Nothing checks for it.

The regime exists because a map costs more than a thread's share of the
bandwidth: the A500 runs double precision at 1/64 of single, and a map of
`ctf_2d` built per element, or per warp, reached 3.5 GB/s where a fill
reaches 93, and the tiles 85 to 90. The A500 is a laptop part that caps
its power under a long kernel that computes, which halves its clock but not
that of its memory, so such a kernel is timed by its best and its median
runs, not its mean. `ctf_1d` and `ctf_2d` are its first programs,
in the plugin's `em/programs/optics/`, which take the coefficients the
library's `make_ctf_phase_coefficients` derives, the CPU's too, and the
portable point forms. Their differential case bounds each element by the
terms of its phase (see `tests/integration/src/em/ctf_tolerance.hpp`).
`translate_half_spectrum_2d`, `resize_half_spectrum_2d` and
`resize_half_spectrum_3d`, in `em/programs/spectrum/`, read their input at the
position as well: a map holds where the batch element's operands start, and the
element reads the spectrum through the input's core. The translation's factor
is `portable::half_spectrum_translation`, computed per element in the type of
the shift from the shift reduced and split once per image in double precision,
which keeps complex64 at the bandwidth of a copy where a double precision sine
per element reaches a sixth of it; the CPU tabulates the factors of the same
phase per axis in double precision. The resizings are gathers by
`portable::get_resized_source_row` along each full axis, exact. The
translation's differential case bounds each element by its modulus (see
`tests/integration/src/em/spectrum_tolerance.hpp`).
`radial_half_spectrum_2d` and `radial_half_spectrum_3d` gather too: an
element reads the profile at its shell, `portable::rounded_square_root` of
its squared radius in 64 bit integers, whose estimate goes through a
single precision square root below `2^32`, so that no element converts a
64 bit integer, and whose integer correction makes the shell the CPU's.
`correct_gridding_3d`, in `em/programs/reconstruction/`, multiplies each
element by the factors of its three axes, the reciprocals of the window's
transform, which the library's `make_gridding_correction_factors` derives
on the host, the CPU's too, kept in one device table per axis extent: the
products are the CPU's, in double precision, with nothing to contract, so
its differential case compares exactly.

`extract_slices`, the builder of `em/skeletons/central_slice/`, runs in two
stages, each its own code. First each volume of the batch, one per position
`kernel_layout::get_packed_count` gives it, is written into its prepared
form, a `volume_texture`: a 3D CUDA array of the voxels `g` of the full
spectrum from `g_x = -7` to `N / 2` and from `-N / 2` to `N / 2` along `y`
and `z`, each `V(g)` read by `portable::find_stored_voxel`, the CPU's three
`x` ranges as a point rule, times its phase, the parts interleaved
(`float2`, or `int4` read by `__hiloint2double` for complex128), written
through a surface. Then a core map over the slices reads them by point
fetches, the window in software from the portable windows, with the volume
operand replaced by the table of the textures (`with_packed_operand`). The
7 guard planes, `REXLIB_CUDA_MAX_WINDOW_TAPS - 1` for every window, hold
the voxels of a sample that straddles `g_x = 0` as they are; only a sample
whose voxels all lie below 0 is mirrored, read at `-g` and conjugated, and
its voxel `-N / 2` of an even `N` is the plane `N / 2` at its own `(g_y,
g_z)`. Border addressing makes a voxel beyond `N / 2` read 0, with no test.
The map of a slice holds its frame (`portable::slice_frame`), its phase
(`portable::half_spectrum_translation`) and where its texture and radial
weights are; an element tests `portable::get_slice_shell` and its weight,
and computes `K` as the CPU does, the row's base from a double product and
the column's term by `__fmul_rn` and `__fadd_rn`: an `fma` moves `K` by an
ulp, which the differential case catches. Each tap count of a window has
kernels of its own (`slice_extraction_launchers::find`), so that the
weights of `x` and `y` stay in registers; those of `z` are worked out in
its loop, which is unrolled only for one and two taps: unrolled in full, a
window of 3 or 4 voxels took so many registers that it ran 1.1 to 1.6
times slower. The fill is one thread an element, not a grid sized by
`make_launch_geometry`: that one asks 8 blocks of 256 threads of each
multiprocessor, an sm_86 holds 6, and the last 2 then run their share
nearly alone, three times slower. Against reading the operand in
place, the prepared array is 1.5 to 3 times faster on the A500 (the spike
of A7's WP5); a prepared copy in linear memory is 1.3 to 2 times slower,
and hardware trilinear filtering would break the contract by its 2^-8
weights. The arrays are kept by `prepared_volumes`, one per device in the
program cache, which issues the fill and the read under one lock: the fill
waits for the reads still running, and a read on another stream for the
fill. A launch fills only when the volumes do not hold its source: the
volume operand with the stamp its command gives it, which the queue hands
every program (`launch_context::get_input_stamp`), asked
`has_contents_of` against the source of the last fill, and where each
volume starts in it, which the walk of the output decides. A fill forgets
the source before it starts and keeps the new one once it is issued whole.
Its differential case bounds each element by
`(taps^3 + 8) eps |r| sum |kappa V|`, and in complex128 also by what the
CPU's phases lose by rounding their angle before reducing it (see
`tests/integration/src/em/slice_extraction_tolerance.hpp`).

`weight_precision::coarse` with the linear window reads complex64 with one
linear fetch a sample (`slice_extraction_launchers::get_coarse`), the
hardware's weights in place of the triangle's, mirrored as the point
fetches are; a mirrored sample of an even `N` that reaches `g_x = -N / 2`
takes the exact loop. Every other window, and complex128, which has no
linear texture, weigh exactly. The contract lets each weight differ by
2^-6, and the Programming Guide's 8 bits of fraction are no bound on what
a device does, so the builder takes the coarse kernels only for a device
that `probe_coarse_weights` passed: a delta read through a
`volume_texture` at 513 fractions a voxel along each axis in each of the
8 cells around it, each weight against the exact one within 2^-6 less the
2^-12 that offsetting the coordinates into the array may round. The answer
is kept per device in the program cache. An RTX A500 passes it: its weights
are multiples of 2^-8, off by up to 2.3 2^-8, and the 8 sum to 1 within
3 2^-8. Its differential case adds 2^-6 |r| sum |V(g)| over the 8 voxels in
complex64.

`insert_slices`, the builder `slice_insertion_program_builder<Op,
SampleWeight, PrepareLaunchers>` of `em/skeletons/central_slice/`, runs in
runs of slices, each a prepare stage and a gather. The prepare stage writes
each entry of the run, a slice of an accumulator pair, into scratch: its
samples summed over its images and shifts, `v = sum w r a X P` and
`d = sum w r b`, in the CPU's order, images then shifts, the translation
`P` of each shift built once per block into shared memory from `c + t + s`
summed in double precision; the row bases `(T)(k_y y_step)` from a double
product, as the CPU rounds them; the shells an image inserts (a shift
weight that is not 0 and a radial weight that is not), which are the
CPU's sample set with `get_slice_shell`; and the slice's geometry
(`slice_insertion_geometry`), which marks a frame that is not finite
inactive, as the CPU's `clip_row` does. The gather is a block per tile of
8^3 stored voxels and accumulator pair, 256 threads of 2 voxels: it culls
the run's entries against its tile, 256 at a time, keeps the hits in
their order by a ballot, and for each hit sums the slice's terms at each
voxel and its aliases (`portable::find_voxel_aliases`) from 0 by
`gather_slice_voxel`, then adds them times the volume's phase to a
register that started at the accumulator, or at the output after the
first run, and stores once. `gather_slice_voxel` bounds the candidate
samples of a voxel by the frame's pseudo-inverse, widened by the rounding
of `K` in the real type, and lets the window decide: `K` is the CPU's,
`__fadd_rn(base, __fmul_rn(k_x, x_step))`, so both sides add the same
terms, those of weight 0 included, which a NaN sample shows. A sample of
the column `k_x = 0` adds only to the voxels the accumulators store, as on
the CPU: its terms at `g_x < 0` are the conjugates its mirror in the
column adds. Each voxel adds its slices in order whatever the runs, so two
launches give the same bits, and so does a batch cut along its slice or
accumulator axes into calls made in order; a cut along its images or
shifts does not, on the CPU either, since those are summed first. The
runs hold as many slices of each pair as
`REXLIB_CUDA_SLICE_INSERTION_SCRATCH_BYTES` takes, and at least one. The
gathers are kept by window kind, real type and parity of `N`
(`slice_insertion_gather_launchers::find`), shared by the insertions; an
insertion adds its prepare stages, one per real type, and its sample
weight, the policy that names its inputs and gives a sample's weights per
image: `unit_sample_weight`, `spectrum_sample_weight` (W(k) read at the
stored element) and `ctf_sample_weight` (the portable point form of the
CTF, built per thread and image from the coefficients the host derives as
the CPU does), in `em/programs/reconstruction/`. Their differential cases
bound each element by `(2 Q + 64) eps (|A| + sum kappa |w r a| |X|)` over
its `Q` terms, whatever order adds them, plus `sum kappa |w r| delta |X|`
for a CTF, whose two sides lie within the `delta` of `ctf_distance`; the
bound is infinite where a product either side forms may overflow, since
the two form them in different orders (see
`tests/integration/src/em/slice_insertion_tolerance.hpp`). They hold on x86
hosts, where the CPU's `K` is not contracted.

The gather is register-bound: ptxas gives it 128 registers a thread, and
what passes them goes to the stack. Its loops over a thread's voxels, the
cull's boxes and a voxel's aliases are unrolled to their fixed bounds of
2, with the run-time counts as tests: rolled, their arrays lived on the
stack, and the gather ran 1.7 to 4.4 times slower on the A500 (the box
window the most). A count never indexes an array the hot loop reads:
`find_voxel_aliases` writes both entries of each axis by selects, which
took 4 to 19 % off. A voxel tests the plane alone (`slice_meets_voxel`)
before its candidates, 8 to 10 % faster; the cull's box test there, with
the disc's bounds, spilled and made a batch of one slice twice as slow. A
thread reads its voxels at the tile's first hit, and a tile that no slice
of a run meets neither reads nor writes when its voxels start where they
are stored (after the first run, and in place, which the block finds from
the pointers and strides, as the CPU does): one slice into a volume of
256 is 3 times faster, at 4 % for large batches. Building the
translations once per block and image costs the prepare stage little
with many shifts (0.1 ns an element, image and shift, as the spike), but
with one image and one shift its blocks wait on one thread's chain of
double operations, and it is 5 % of the call. The A500 of the laptop
runs under a 20 W cap, so its clocks, and every time, move with the load
before a run: compare variants back to back, and against the spike after
the same warm-up.

`match_ctf_slices_likelihood` and `correlate_ctf_slices`, the builder
`slice_matching_program_builder<Op, Transfer, Statistic, RowsLaunchers>`
of `em/skeletons/central_slice/`, are a product of four groups of axes
cut into tiles. Core's `slice_matching_layout_plan`,
which the CPU uses too, sorts the axes of the frame into slices, images
and shifts, and `slice_matching_layout` splits the slice axes in two: the
pairing, along which an input of a row steps (the image, its transfer, the
radial weights, the shift), and the columns, the slices that the rows
share. For each element of the pairing the hypotheses are a matrix, a row
per image and shift and a column per slice. Images that share their
orientations have one such element and images with their own have one
each, so classes by orientations or the tilts of a particle need no code
of their own. Within a group the kept axes, those of the scores, are major
and the reduced ones minor. One table of offsets, a row per element of
each group and a column per operand, gives where anything of a hypothesis
is as a sum of four entries. The samples of a slice are those of the
CPU's `slice_disc` sorted by shell (`slice_samples`, a device table per
extent, with the samples up to each shell), so that a block stops at the
last shell with a radial weight, which only the device knows: every grid
is sized by the shapes alone and nothing is read back. A launch issues the
last shell of each element of the radial weights and then, per run: the
slices that a hypothesis uses, one whose score to add to is not minus
infinity; what the samples of each share, its frame and the translation
of its transform, in double precision as on the CPU, a thread a slice; the
slices, a thread a sample, read from the prepared volumes of
`extract_slices` by its gathers (`slice_sample_gather.hpp`, which both
launch tables include), so that a volume either has read is filled once
for both; the live hypotheses and, per row group, the columns that any of
its images keeps, compacted in order into a list; the phase factors of
each shift along each axis, in double; the state of the transfer of each
image, a thread an image, and per image `Q = m r c X` and `w = m r c^2`
up to its last shell (`slice_matching_rows_launch.hpp`, which the
operation instantiates with its transfer, `ctf_transfer`); the power `sum w |S|^2` per live image and column; the product
`Re sum conj(S) Q p_x p_y`, a block per tile of rows and of listed
columns, with its operands in shared memory and its inner product a piece
of its own (`core_tile_product`); and the fold, which adds `2 X - P` in
double in the CPU's order, the slices of a score in order and the rows of
a slice in order, and writes the score to add to plus the sum. A score
that reduces slices folds in two launches, a thread a slice for its rows
and a thread a score for its slices.

The tile of the product follows from the shifts of an image alone: the
smallest of 8 by 128, 32 by 128 and 128 by 64, rows by columns, with a row
for each (32 by 64 for complex128), and a row group is the images that
fill its rows, never those of two kept images. The samples are cut into
parts of `REXLIB_CUDA_SLICE_MATCHING_PART_SAMPLES`, which a block sums in
the real type from 0 in the order of the samples, and the parts are added
in double: no sum is atomic, so two launches give the same bits, and the
bits do not depend on the device. A part that the rows of a tile share
ends at the widest of their last shells, and each row adds only the parts
up to its own: where the images of a tile end at different shells, a
sample of a slice past the end of one, in the part where it ends, is
multiplied by 0 rather than left unread, so a NaN there shows where the
CPU does not read it. The runs are planned at build from the shapes
alone, under `REXLIB_CUDA_SLICE_MATCHING_SCRATCH_BYTES`: a range of slices
is cut first, since extracting is the dear stage, and its row groups next,
between kept elements wherever a run holds a whole one. A score is then
read and written by one run, which makes the matching safe in place, the
uses of a range being worked out before its first fold. Only where the
hypotheses of one score pass a run are its sums kept in double across the
runs and written by a last launch, and only then do the bits depend on
the budget, through the order of those sums. A reduced axis of the slices
without elements leaves no hypothesis, and the scores are those to add
to; a kept one leaves no score and nothing is launched.
`weight_precision::coarse` changes the extraction alone, under the rule
of `extract_slices` (`can_use_coarse_weights`). The differential cases
bound a score by what the two sides' samples and transfers may differ by,
carried through `2 Re(conj(P) X) - |P|^2`, plus the rounding of the
terms and of their sums (see
`tests/integration/src/em/slice_matching_tolerance.hpp`).

On the A500, with slices and a volume of 128, the linear window and
complex64, 8 images against 1024 orientations they share and 32 shifts
take 11.0 ms: 2.3 the extraction, 1.6 the power, 6.1 the product and 0.35
the fold. One shift takes 5.0 ms and 8 take 7.7; radial weights that end
at shell 32 take 3.6 and at shell 16, 1.6; scores that keep an eighth of
the orientations take 2.0 when the images keep the same ones and 5.6 when
each keeps its own; the nearest window takes 10.2, Kaiser-Bessel of half
width 1.5, 15.3 and of 2.0, 21.9, of which 14.2 extracting; coarse weights
take what exact ones do, the extraction being 2.3 ms either way; and
complex128, which is not tuned, 106, of which 81 in the product. Images
with their own orientations pay for each slice three times, written once
and read by the power and by the product: 8 images with 1024 orientations
each and 32 shifts take 51 ms (24.7, 18.2 and 11.1), and 4096 images with
one orientation each and 8 shifts take 105, of which 62 in the product,
whose tiles then hold one column of 128: these, and the tile of images
with few shifts, are BACKLOG entry 20. What a slice or an image shares
is worked out by a thread of its own, never by each thread of a sample
nor by one thread its block waits for: the frame and the translation of
a slice, in double, made the extraction of the first case take 26.6 ms a
thread a sample and 5.7 a block, and the sine and cosine of a CTF made
the rows of 4096 images take 51 ms where they take 8.7. A thread of the
product that owns no sum to write adds nothing, which took the 4096
images from 78 to 62 ms. A thread that folds 1024 reduced slices waits
for the parts of each in turn, 4.4 ms where the two launches take 0.6.
Of the tiles, at 32 shifts 32 by 128 took 6.0 ms in the product against
12.6 for 8 by 128 and 7.2 for 128 by 64; at one shift 8 by 128 took 1.2
against 1.5 and 2.6. A tile of 128 by 64 filled with images whatever
their shifts was never the fastest, and took 4.1 ms against 1.6 where
the images keep different orientations, so there is no second grid.
The grid of the extraction has the slices fastest, so that the blocks in
flight are the same samples of consecutive slices: where consecutive
slices have neighbouring orientations, as those of an image in a local
search, they read the same voxels while the cache holds them. With slices
of 256 from a volume of 512, 5 images with 205 orientations each within 3
steps of a pixel at Nyquist and 32 shifts take 19.5 ms, and 71.5 with
orientations in no order, the extraction taking 0.44 ns a sample against
2.5. What this leaves open is BACKLOG entry 21.

What a statistic owns is a parameter of the builder, as on the CPU:
`slice_likelihood_statistic` and `slice_shell_statistic` say which input is
which, the mark that skips a hypothesis (minus infinity for a score to
add to, 0 for a weight), the tiles, the measure of their scratch, and the
stages of a run and of the last launch. The uses, the extraction, the
phases and the rows are the skeleton's, and the table has a column for
the mark and for each of two accumulators and outputs. A mark that steps
along no reduced axis of a group is read once a kept element of it, and
one that does at every element. The correlation sums by shell, and a unit
is an element of the pairing, an image, a kept element of the columns
and one of the shifts, so a row group is one image. A block per unit
gathers the marks of its columns and shifts, sums the live ones of each
column in double, and lists its columns with a live mark in order, by a
ballot per warp. A thread per unit and sample walks that list: it sums the
live shifts of a column into one factor in the real type, in order, as
the CPU's `shift_phases::sum_factors` does, and adds `Re(conj(S) Q F)` and
`w |S|^2` times the sum of the weights, each in double. A thread per unit
and shell then adds the samples of its shell, which are contiguous, and a
thread per element and shell adds the units of its element in order to
its accumulators; where an element is one unit, the two are one launch.
A unit without a live column writes no terms and adds 0. No sum is
atomic, so every launch gives the same bits, and only where the units of
an element pass a run do they depend on the budget, as for the scores.
The differential cases bound a shell by `w r m |dP| |X|` for the cross
term and `w r m (2 |P| |dP| + |dP|^2)` for the power, plus the rounding
of the terms and of their sums (`measure_shells` in
`tests/integration/src/em/slice_matching_tolerance.cpp`).

On the A500, with slices of 128 from a volume of 256, the linear window
and complex64, 8 images against 1024 orientations they share and 32
shifts, sums of each image take 5.7 ms where 7181 hypotheses are live,
of which 3.5 extracting and 0.96 in the terms, and 5.1 for 128
orientations with every hypothesis live, 2.6 in the terms: the A8 spike's
terms, a thread per image and sample with lists of live transforms, took
2.1 and 7.2. Reading the marks through the table for every sample, and
summing the weights in double for every shift, took the terms 21.5 and
12.2 ms. Sums of each orientation take 15.9 and 12.1 ms: there a unit is
an image and an orientation, most units of the sparse case have no live
hypothesis yet take a thread a sample in the terms, 53 % of the call,
and the threads of the shells of the dense case each walk a segment of
their own, 42 %. What this leaves open is BACKLOG entry 22.


The radial averages `half_spectrum_radial_average_2d` and
`half_spectrum_radial_average_3d` are the builder of
`em/skeletons/half_spectrum_radial/`, which gives the CPU's bits: a thread
owns a shell and walks it in the CPU's order, the rows of each slab of
`portable::half_spectrum_slabs`, the columns of each row that
`portable::half_spectrum_frequencies::get_shell_columns` gives in closed
form, adding in double precision from `+0.0` and folding the slabs left to
right. A float32 element adds by `fma`, exact since the product by the
multiplicity is, and a float64 element by `__dmul_rn` and `__dadd_rn`, as
the CPU does unfused; a CPU compiled with contraction may fuse the latter,
which the x86 hosts the differential case runs on do not. A thread takes a
batch element, a slab and a shell, shells fastest, so that the lanes of a
warp read neighbouring columns of the same rows, and writes its sum and
count to scratch; a second launch folds the slabs of each shell in order.
The work is shared out by the shape alone, `B·K·S` threads for `B` batch
elements of `K` slabs and `S` shells, in groups of batch elements whose
scratch stays under `REXLIB_CUDA_HALF_SPECTRUM_RADIAL_SCRATCH_BYTES`.
Atomics would lose determinism, a sort would multiply the traffic, and a
reduction over elements read in order, segmented by shell, would lose the
CPU's order and hold a shell array per warp in shared memory, which grows
with the extent. A thread finds the columns of its shell in each row it
reaches, which costs two integer square roots for each row it crosses,
more than one for each element of an image: the A500 averages float32 at
15 to 30 % of a fill's bandwidth, float64 at 30 to 60 %. A thread that
took a batch element whole, the batch fastest, read each sector for one
element of one image and reached a fifteenth.

The radial powers `half_spectrum_radial_power_2d` and
`half_spectrum_radial_power_3d` are the same builder and the same walk with
another tally, the parameter of the kernels that says how an element is
added to the sum of its shell: `half_spectrum_value_tally` adds a real
element, and `half_spectrum_power_tally` the squared modulus of a complex
one. A tally rounds as the CPU's does: the squares of a complex64 element
are exact in double precision, so it adds them by `fma`, and those of a
complex128 element go through `__dmul_rn` and `__dadd_rn`.

The radial cross powers and correlations, `half_spectrum_radial_cross_power_2d`,
`half_spectrum_radial_correlation_2d` and their 3D siblings, are the same
builder over two half spectra, each with its own strides. The builder, its
plan, program and launchers take the number of half spectra as a template
parameter, and the tally says the rest: `sum_type`, what a thread keeps of a
shell and leaves in scratch; the call that adds the elements at one position;
`merge`, which the second launch folds the slabs with; and `finalize`, the
value of a shell. The tallies of a mean take the last two from
`half_spectrum_mean_tally`. `half_spectrum_correlation_tally` keeps the sum
of the cross power and those of the two powers, and its `finalize` rounds the
square roots, their product and the division as the CPU does.

The counts of the shells, `half_spectrum_radial_count_2d` and
`half_spectrum_radial_count_3d`, are elementwise programs of functors that
hold the extent, `portable::half_spectrum_radial_count_2d_functor` and its
3D sibling, called with `core_index_tag`: an element adds up, in integers,
what each row it crosses counts for
(`portable::half_spectrum_frequencies::count_frequencies`, which the
averages count with too) and rounds once, so it is the CPU's bit for bit.

A roll program, an operation that shifts its input cyclically along the
axes it names, is the builder of `skeletons/roll/`,
`roll_program_builder<Op, ShiftPolicy>`, with no kernel of its own. It
plans with core's `roll_layout_plan`, the CPU's too, into `2^k` blocks for
`k` shifted axes, each a `kernel_layout` in bytes, and `roll_program`
copies them one after the other in stream order with the copy kernel of
the element type into itself, `copy_launchers[t][t]`, which moves words
of its size. `ShiftPolicy` gives how far an axis moves:
`portable::fftshift_shift_policy` and `portable::ifftshift_shift_policy`
for `fftshift` and `ifftshift`, whose programs are registrations only. A
gather in one launch would spare the launches of the smaller blocks, but
needs kernels of its own, and on the lookup skeleton it would cap the
shifted axes at `REXLIB_CUDA_MAX_CORE_RANK`, where the blocks take
any number; what the extra launches cost is BACKLOG entry 15. Its
differential case compares exactly, with a second check of the raw bytes
of NaN payloads.

A program that runs a library of the toolkit reaches it through an adaptor
in `libraries/<library>/<family>/`, such as `libraries/cufft/fft/`: the only
`.cpp` files that include the library's header. The skeleton takes the
adaptor as a policy and the program's registration passes it in, so neither
includes the library (see [backend layout](backend-layout.md)). What the
library plans or builds once and reuses, such as a cuFFT plan, is kept in
the `program_cache` the builder is handed, under a key that names the
device's ordinal and everything the library planned for, looked up with
`touch` and otherwise built and `store`d; with no cache the program owns its
own. A program holds what it found by `shared_ptr`, so an eviction never
destroys a resource a program still holds. A work area the library asks for
is never allocated by it: the program asks for it as scratch, on the
device, aligned to `REXLIB_CUDA_COALESCE_ALIGN_BYTES`, and hands it to the
library at each launch. A resource that runs out of memory as it is built
throws `std::bad_alloc`, and nothing trims the cache or retries. The same
holds for a `device_table`, values derived on the host, such as the factors
of an axis or a window's table, copied once into memory of the device when
the program is built and only read after: the copy goes through a stream of
its own, waited for before the table is stored, so a launch never waits
and a table from the cache is complete on every stream. A builder handed a
cache never makes a table outside it: an eager call builds a program and
drops it, and the table's destructor waits for the kernels that read it, so
the host would block on every call. Values a build derives on every call
anyway, such as an insertion's offsets, are found by the values themselves,
`find_device_table(cache, ordinal, values)`, under a
`device_table_values_key` of the device and their bytes, a key that misses
nothing they depend on. A resource
of one device that queues share holds a mutex across everything it is told
for one launch, such as cuFFT's stream and work area and the execution
itself, and records an event after each use, through
`stream_use_events`: the event is reserved before the use is issued, so
that what may fail fails before it, and recorded after it, on failure too
when part of it was issued. Its destructor waits for those events before
it destroys it, since a queue keeps the buffers of a command alive past
`submit` but not its program. A resource evicted from the cache is
destroyed inside the `store` that evicts it, so that `store` waits for its
uses, and freeing its memory synchronizes the device. Calls into a library go
through a macro of its own beside the adaptor, `REXLIB_CUFFT_CHECK` and
`REXLIB_CUFFT_CHECK_NO_THROW`, which throw and write as the runtime's do,
and `std::bad_alloc` where the library ran out of memory.

A Fourier transform program is the builder of `skeletons/fourier/`,
`fourier_program_builder<Op, Transform>`, where `Transform` is a
`complex_fourier_transform<Fft, Direction>`, a
`real_to_complex_fourier_transform<Fft>` or a
`complex_to_real_fourier_transform<Fft>`, and `Fft` the adaptor,
`cufft_fft`, whose `supports` is the builder's support predicate. A
transform along more than three axes is unsupported, as is half
precision; nothing decomposes it. `fourier_plan` plans on the host: it drops
the transformed axes of one element, orders the rest by the strides of the
output, and finds each operand direct, when its strides along them nest as
cuFFT's advanced layout takes them, or staged. The batch of the cuFFT plan
is the largest coalesced batch axis with positive strides; the host walks
the others, one execution per position. A staged input, a real one
included, is copied into the output, or into dense scratch when the output
is staged too, and transformed in place there; a staged output is written
to dense scratch and copied into place. The scale the normalization asks
for is a pass of its own, in place on the output or fused into the copy out
of a staged one, multiplying each part by the factor in the part's type, as
pocketfft does; what that pass costs, with the half precision and the
axes left out, is BACKLOG entry 16. One plan serves `fft` and `ifft`, since
cuFFT takes the direction when it executes. A complex transform along no
axes, or along axes of one element only, is a copy. The kind of a
transform, `fourier_transform_kind`, is part of its geometry and so of
its plan's key. A real transform halves the last axis named, which cuFFT
takes as the innermost of its layout: the other axes are ordered before
it whatever the strides, the halved axis is kept whatever its extent, and
each operand is direct when its strides nest in that order, in its own
extents. Otherwise it is staged through one scratch buffer, dense in
elements of the half spectrum, whose real view keeps the halved axis's
stride and doubles the others, so that a transform between the two views
runs in place. cuFFT takes a real operand only where it starts on a whole
complex element, so a real operand is direct only when its offset and its
strides along the batch axes the host walks are even. A half spectrum is
always staged, since cuFFT may
overwrite the input of a transform to a real output, and the copy that
stages it carries the scale. The scale counts the samples of the signal.
Its differential case bounds each element by the Euclidean norm of the
line it is a transform of, a half spectrum's by `√2` times its own, with
one more level for a real transform (see
`tests/integration/src/fourier/fourier_tolerance.hpp`). The result of
`irfft` on a spectrum that is not that of a real signal is the backend's:
cuFFT differs from pocketfft on some shapes, so the differential case of
`irfft` prepares its spectra as the half spectra of real signals.

A program is done when its differential case passes on a GPU: it agrees
with the CPU over random values and over the layouts and the memories of the
sweep (see [tests](tests.md#the-differential-harness)). The case goes in the
integration suite's test file of its operation, beside the cases of what
only the plugin does, such as waiting for the CPU or copying an array onto
itself. The elementwise operations of a category share one file,
`test_<category>.cpp`, which lists its subjects: an operation, the count of
types its rule admits, the inputs it defines a result for and the tolerance
of each output. Its cases are those of every category, written once in
`tests/integration/src/elementwise/` (see
[tests](tests.md#elementwise-operations)), and each is a call over the
subjects. The inputs are sets of domains that together cover what is defined
and nothing else. A tolerance that is not exact has its error
analysis written beside it, and is the bound the analysis gives, not what a
run measured. A new program adds its subject there, and its launch table to
the unit test of the category, which holds it to the types the type rule
takes. The reductions are listed the same way in `test_reduction.cpp`,
whose cases are written once in `tests/integration/src/reduction/` (see
[tests](tests.md#reductions)).

The steps to add such a program, the gates it passes and what makes it done
are the skills `add-cuda-elementwise-program` and
`add-cuda-reduction-program`, in `.claude/skills/`.

Declarations are documented with Doxygen comments: `@brief`, `@param`,
`@return`, `@throws` and `@pre`. A plan asserts what the operation's rules
guarantee rather than throwing (see
[backend layout](backend-layout.md#rules)).

Every call into the CUDA runtime goes through one of three macros from
`plugins/cuda/src/hardware/error.hpp`, which record the call and where it was
made:

| Macro | On failure |
|---|---|
| `REXLIB_CUDA_CHECK` | Throws `cuda::error` |
| `REXLIB_CUDA_CHECK_ALLOCATION` | Throws `std::bad_alloc` when memory ran out, with the runtime's last error cleared, since a caller may recover; `cuda::error` otherwise |
| `REXLIB_CUDA_CHECK_NO_THROW` | Writes to the standard error stream; for destructors and other `noexcept` code |

Logging goes through `REXLIB_CUDA_LOG_TRACE` … `REXLIB_CUDA_LOG_CRITICAL`, and
`REXLIB_CUDA_LOG_LEVEL` sets the level compiled in.

The plugin and the core it is loaded into have to agree on the C++ ABI: the
plugin boundary is a C++ ABI boundary, which the loader checks; see
[plugins](plugins.md).
