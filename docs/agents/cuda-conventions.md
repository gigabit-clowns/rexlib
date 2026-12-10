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
base of its own. A builder checks no argument: it only sees operands the
operation's signature admits, and asserts what the rules guarantee (see
[plugins](plugins.md#the-backend-surface)).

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

A kernel sees an element through `numerical/`: half precision as its bits,
a complex value as its two components, both laid out as on the host, and it
computes in `float` and `::cuda::std::complex`. `convert` converts as the
CPU's `cast` does, so both backends give the same bits; a floating point
value out of the range of an integer it converts to is undefined on both.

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

A program is done when its differential case passes on a GPU: it agrees
with the CPU over random values and over the layouts and the memories of the
sweep (see [tests](tests.md#the-differential-harness)). The case goes in the
integration suite's test file of its operation, beside the cases of what
only the plugin does, such as waiting for the CPU or copying an array onto
itself.

Declarations are documented with Doxygen comments: `@brief`, `@param`,
`@return` and `@throws`.

Every call into the CUDA runtime goes through one of three macros from
`plugins/cuda/src/hardware/error.hpp`, which record the call and where it was
made:

| Macro | On failure |
|---|---|
| `REXLIB_CUDA_CHECK` | Throws `cuda::error` |
| `REXLIB_CUDA_CHECK_ALLOCATION` | Throws `std::bad_alloc` when memory ran out, `cuda::error` otherwise |
| `REXLIB_CUDA_CHECK_NO_THROW` | Writes to the standard error stream; for destructors and other `noexcept` code |

Logging goes through `REXLIB_CUDA_LOG_TRACE` … `REXLIB_CUDA_LOG_CRITICAL`, and
`REXLIB_CUDA_LOG_LEVEL` sets the level compiled in.

The plugin and the core it is loaded into have to agree on the C++ ABI: the
plugin boundary is a C++ ABI boundary, which the loader checks; see
[plugins](plugins.md).
