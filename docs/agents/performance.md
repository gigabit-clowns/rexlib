# Performance

How a performance decision is taken, how a kernel is written and how a
benchmark is read.

## Deciding

A decision is reasoned from what holds on any machine: the order memory is
walked in, the number of passes over it, a dependency chain, an instruction
count, what can run in parallel. A benchmark then confirms the direction
the reasoning predicted. When it contradicts the reasoning, the reasoning
is wrong or incomplete and is taken up again; the benchmark never picks the
value.

Nothing is fitted to one machine, one compiler or one dataset: not a
constant, not the structure of a loop, not a comment. A choice that suits
only the shapes of the benchmark is fitted as much as one that suits only
the caches of the machine it ran on.

A design without a threshold comes first, such as giving the threads to the
level with more elements to offer. A threshold that cannot be avoided is a
reasonable guess, and its comment and its pull request say that it is one.

## Kernels

A kernel is the form any compiler handles well: a plain loop over
contiguous memory, with no call out of line, no branch and no library call
per element. Its code per element is in a header.

| Write | Instead of |
|---|---|
| `sin`, `exp` and the like over a buffer, with [`resolve_run_function`](#elementary-functions) | A call to one per element: without `-ffast-math`, which the library does not use, it has no vector form |
| A complex product on its real and imaginary parts | `std::complex` multiplication, which calls the library for NaN operands |
| A later pass that skips the element, or a select between integers | `condition ? expression : 0` on floating point values |
| A signed 32-bit index where it converts to floating point | `std::size_t` |
| Scratch in a `std::array` on the stack of the caller | Scratch the compiler cannot prove apart from the operands |
| A reduction into `unsigned` | A reduction into `bool` |
| `isgreater(x, y) \| (isnan(x) & !isnan(y))` | A branch on `isnan` |

### Elementary functions

The CPU backend evaluates an elementary function of float32 or float64
elements over a run, through what `resolve_run_function`
(`numerical/elementary_run_functions.hpp`) gives for it, and writes no such
function itself: Highway evaluates them. A kernel resolves the function when
it is made and not in every run, and hands it a buffer of its own on the
stack, a block at a time: the arguments are computed in one loop, the
function is evaluated, and its results are used in another. An elementwise
operation takes the kernel of `elementary_kernel_factory` instead.

The result of an element depends on its arguments alone, so a kernel may cut
its elements into runs as it likes. The header lists how far a result lies
from the exact one and over which arguments; every other argument, zeros,
subnormal numbers, infinities and NaNs included, is evaluated by the C
library, one by one. A processor with another instruction set may give other
bits within the same distance.

The function that gives a sine and a cosine evaluates Highway's `Sin` and
`Cos`, and not its `SinCos`: near a multiple of pi / 2 that one loses most of
its digits, although it states a distance of 1.

`tan`, `cosh`, `cbrt` and `pow` are not in the release of Highway the library
uses. They keep a call per element, as half precision and the complex types
do.

With gcc, `-fopt-info-vec-all=<file>` says what was vectorized and why not;
it appends, so each compilation gets a new file.

## Benchmarks

`rexlib-benchmarks` times the functions of `functional/` and `em/functional/`
on a device, the CPU unless `--device` names another:

```
REXLIB_PLUGINS_PATH=<directory of the plugin> \
	rexlib-benchmarks --device cuda "[arithmetic]"
```

A benchmark calls `measure` (`benchmarks/src/fixtures/measure.hpp`) and never
Catch2's `BENCHMARK`: `measure` stops the clock once the arrays the call
returns are computed, where a device that runs commands later would otherwise
be timed queueing them. The call reuses its outputs, which `measure` lets a
first, untimed run allocate. A function that returns two arrays allocates
into neither of the empty outputs it is given, so its call assigns what it
returns. An operation the device cannot run is reported and left out.

The inputs come from `make_array`, beside `measure`. What it returns has a
known [content stamp](arrays-and-commands.md), so an operation that keeps what
it prepares from an input, as the slice extraction does with its volume, is
timed with it prepared. An array filled through `get_host_data` has none, and
would be prepared again in every call.

The time is that of one call as the host sees it, launching and waiting
included, so a kernel of a few microseconds is not what it measures: a
profiler is.

`rexlib-cpu-benchmarks` times the internals of the CPU backend.

Two variants are compared back to back, one case per process, with a pause
between them: timings taken at different moments on one machine are not
comparable. A change to a kernel is backed by instruction counts, from
callgrind, beside the wall time.
