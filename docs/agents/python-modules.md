# Modules

The submodules of the extension and the modules of the package, and what each
holds.

## The binding's modules

The submodules follow rexlib's directories, not its namespaces. rexlib has
four namespaces — `rexlib`, `ops`, `em` and `cpu` — and none of
`hardware`, `dispatch`, `layout`, `ndarray`, `numerical` or `functional` is one of
them: everything under those directories is flat in `namespace rexlib`,
`rexlib::device` and `rexlib::array` and `rexlib::add` alike. The paths are
the only place rexlib separates these areas, so the paths are what the
submodule names come from.

It reaches through nesting where rexlib's directories nest. An area under
`em/` sits inside `namespace em` the way `core/hardware/` sits inside
`namespace rexlib`, so it binds as `em.<area>` rather than as `em`, even where
its functions carry no qualifier of their own. A backend does the same: what
is under `backends/cpu/hardware/` binds as `backends.cpu.hardware`. The path
is what keeps the areas apart, which is why it is the path and not the
function name that names them. See #143.

`_binding` carries at its top level what the directories below it sit in:

| Module | From | Holds |
|---|---|---|
| `_binding` | `python/src/core/*.cpp` | `Version`, `Plugin`, `PluginManager`, `ServiceCatalog`, `rexlib_version` |
| `_binding.numerical` | `python/src/core/numerical/` | `NumericalType`, and the `float16_t` type caster |
| `_binding.ndarray` | `python/src/core/ndarray/` | `Array` and its buffer protocol, `ArrayDescriptor`, the functions that put an array's memory in a DLPack capsule and take one out, and the type caster that loads `const_array_ref` and `array_ref` from an `Array` |
| `_binding.layout` | `python/src/core/layout/` | `Slice`, and the type caster that loads a `dynamic_subscript` from an int, a `Slice`, `...` or `None` |
| `_binding.hardware` | `python/src/core/hardware/` | Devices, sessions, queues, memory resources |
| `_binding.backends.cpu.hardware` | `python/src/backends/cpu/hardware/` | `create_cpu_device_session`, a session on the CPU over a thread count of the caller's choosing |
| `_binding.dispatch` | `python/src/core/dispatch/` | `ExecutionContext`, `Dispatcher`, `ProgramService` |
| `_binding.ops.fourier` | `python/src/ops/fourier/` | `FourierNormalization`, the convention of the Fourier transforms |
| `_binding.functional` | `python/src/functional/` | The operations, each taking an explicit context |
| `_binding.em.ops.parameters` | `python/src/em/ops/parameters/` | The types the parameters of the operations of `rexlib::em` are made of: `GriddingProfile`, `GriddingWindow`, `CtfOptics`, `WeightPrecision` |
| `_binding.em.functional` | `python/src/em/functional/` | The operations of `rexlib::em`, each taking an explicit context |

A submodule is created by the `main.cpp` above it, which then hands it to the
`bind_` function of the directory it stands for: `python/src/main.cpp` creates
`hardware` and hands it to `bind_hardware`, and a directory that nests does
the same one level down. Each names its submodules in the order the
declarations need.

## The package's modules

| Module | Adds |
|---|---|
| `_dll_directories.py` | On Windows, puts the prefix's `bin` on the DLL search path, for a wheel and for the default layout |
| `_paths.py` | Locates the CMake package and headers of the rexlib loaded, from where the library itself is |
| `_catalog.py` | The process-wide default `ServiceCatalog`, which registers the plugins installed distributions declare when it is built |
| `_plugins.py` | `discover_entry_point_plugins`: loads the plugins of the `rexlib.plugins` entry points |
| `_session_pool.py` | One `DeviceSession` per device, process-wide |
| `_context.py` | The execution context active on the current thread |
| `_device.py` | `rexlib.device(...)`, the `with` block that activates one |
| `_functional.py` | The operations again, with `context` defaulting to the active one |
| `_ndarray.py` | Installs onto `Array` the Python operators, `__array__` and the two DLPack methods; holds `from_dlpack` |
| `cpu.py` | `create_cpu_device_session`, its thread count optional |
| `em/` | The operations of `rexlib::em`, flat, with `context` defaulting to the active one |

`_dll_directories` is imported first in `__init__.py`, and the order matters:
on Windows nothing else imports until the library is findable. `_ndarray` is
imported for its side effect, before anything can hand out an `Array`.

DLPack is split between the two sides the way everything else is. The binding
builds a capsule and reads one, and reports the version of DLPack it was
compiled against. `_ndarray` holds what the protocol lets either side ask
for: the stream, the device, the version and the copy.

numpy is not imported by the package. `__array__` imports it when it is
called, and only numpy calls it.
