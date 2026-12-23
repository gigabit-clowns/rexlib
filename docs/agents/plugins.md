# Plugins

What a backend plugin exports, what it has to agree on with the core, how it
is loaded and shipped, which part of the core it may use, and how one is
written and admitted into the tree.

## What a plugin exports

A plugin is a shared object that expands `REXLIB_DEFINE_PLUGIN(type)`, from
`rexlib/core/plugin_definition.hpp`, once. It defines two functions with C
linkage: `rexlib_get_plugin_compatibility`, returning the
`plugin_compatibility` the plugin was built for, and `rexlib_get_plugin`,
returning the plugin, which it constructs on the first call, or null when the
constructor throws, since no exception may leave a function with C linkage,
which the loader refuses with a message saying so. The loader
calls the first before anything else of the plugin; only the plugin's static
initializers run earlier, as the shared object loads. They must not call into
librexlib: a plugin the check would refuse could corrupt memory before it is
refused. `program_builder_registry` and `program_builder_registration` are
defined in their headers, so a plugin's builders can add themselves to a
registry of its own during static initialization, as the CPU's do, and the
plugin hands that registry to the `program_service` in `register_at`.

`plugin_compatibility` is plain data of a fixed layout, filled by the
`REXLIB_PLUGIN_COMPATIBILITY` macro where it is expanded: the version of
rexlib from `rexlib/core/version_macros.h`, and the C++ ABI from
`rexlib/core/platform/cpp_abi.hpp` (the Itanium or MSVC family, the standard
library and the setting that changes its ABI, and with MSVC the C runtime,
static or dynamic and release or debug). A
macro rather than a function, because an inline function could resolve to the
core's copy and report the core's build. Fields are only appended; `size`
says how many the plugin knows.

## Loading

`plugin_loader` refuses a plugin with a message naming both sides when it
states no compatibility, or one the core cannot run with: before 1.0 another
minor version, from 1.0 another major version or a newer minor version, and
any other C++ ABI (`src/core/plugin_compatibility_check.cpp`). The family is
the ABI, not the compiler, so a core built with GCC loads a plugin built with
Clang. `plugin_manager` refuses a second plugin of a name it already holds.
`discover_plugins` logs and skips any plugin it fails to load, whatever the
error, so that one broken plugin leaves the others and the default catalog
usable. The shared object of a plugin it
accepts is never unloaded: once registered, what the plugin's code created
(backends, devices, queues, programs, builders) can be held anywhere, such as
a dispatcher, a Python pool or a user's variable, and outlive the manager, so
unloading it would leave them pointing at unmapped code. A shared object it
refuses is unloaded.

`dynamic_library` takes paths in UTF-8 on every platform and resolves every
symbol a library needs as it loads (`RTLD_NOW | RTLD_LOCAL`; Windows binds a
DLL's imports at load), so a plugin that needs a symbol the running rexlib
lacks fails with `dynamic_library_error` instead of at its first call. So
does, on Linux and macOS, a plugin built against another SONAME of rexlib,
which the dynamic loader cannot resolve, before the compatibility check
runs. On
Windows it loads with `LoadLibraryExW` and
`LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS`, so the
DLLs a plugin needs are found beside it, and neither `PATH` nor the working
directory is searched. The platform calls are in
`src/core/system/dynamic_library_handle_{posix,windows}.cpp`, which CMake
picks between.

## Built-in plugins

The CPU backend is a plugin built into the library, and the core names no
backend. `cpu_plugin` registers the CPU device backend and the CPU's program
builders, which add themselves to `get_cpu_program_builder_registry()` through
`REXLIB_REGISTER_CPU_PROGRAM_BUILDER`. A built-in plugin adds itself to
`get_builtin_plugin_registry()` with a `builtin_plugin_registration`, and a
`service_catalog` constructed with `register_builtin_backends` registers
every built-in plugin at itself on construction, through the same
`register_at` as a loaded plugin.

## Plugin wheels

A plugin can also ship as a Python wheel. Its `pyproject.toml` makes a
package directory of its own, never `rexlib/`, the install prefix
(`wheel.install-dir`), so `rexlib_install_plugin` puts the plugin in that
prefix's `rexlib-plugins` directory as it does in any other, and the plugin's
CMake knows nothing of wheels; what only a wheel needs, such as an RPATH to a
library of another wheel, is a standard CMake variable the `pyproject.toml`
sets. The plugin's reference to librexlib resolves to the copy that
`import rexlib` already loaded, by SONAME on Linux, install name on macOS and
module name on Windows. The wheel declares an entry point in the group
`rexlib.plugins` whose value names that package.
`rexlib.discover_entry_point_plugins(manager)` (`python/rexlib/_plugins.py`)
loads every shared object directly in a `rexlib-plugins` directory of each
such package, and warns of and skips what it cannot load; the default catalog
does so when it is built, and a catalog the user builds loads only what it is
told. That is the one discovery route in Python; C++ has the search path,
`rexlib-plugins/` beside the library and `REXLIB_PLUGINS_PATH`.

## The sample plugin

`tests/install/plugin` is a plugin built as a third party builds one, against
the installed rexlib and with nothing but the installed CMake package. It adds
a device backend named `sample`, over host memory, with its own queue and
program type, and programs for `arange` and `copy` in int32 that only that
queue accepts, so the install consumer, counting and copying on that device,
runs the plugin's programs or fails. Its copy program keeps what it makes of
its input (see
[below](#keeping-what-a-program-makes-of-an-input)), and the plugin's own
test, `test_sample_copy.cpp`, built from the same objects as the plugin,
counts how often it makes it. Its `pyproject.toml` builds it as the wheel
`rexlib-sample`, with `rexlib_sample/` as its prefix and an entry point, and
`test_wheel.py` checks that the default catalog loads it. It is the template
for a new backend plugin.

## Running the conformance suite

A plugin's device is checked by rexlib's conformance suite (see
[tests](tests.md)), installed with the library when rexlib was built with
its tests and installed with the component `rexlib_conformance`. The package
gives it as the executable `rexlib::conformance-tests` of the component
`conformance`, which a plugin asks for without requiring it:

```cmake
find_package(rexlib REQUIRED OPTIONAL_COMPONENTS conformance)

if(TARGET rexlib::conformance-tests)
	enable_testing()
	add_test(
		NAME my-plugin-conformance
		COMMAND rexlib::conformance-tests --device my-backend
	)
	set_tests_properties(
		my-plugin-conformance
		PROPERTIES
			ENVIRONMENT "REXLIB_PLUGINS_PATH=$<TARGET_FILE_DIR:my-plugin>"
			SKIP_RETURN_CODE 4
	)
endif()
```

`REXLIB_PLUGINS_PATH` points the suite at the plugin as built, ahead of an
installed copy of it, which is then skipped as a duplicate. Every case whose
operation the device cannot build a program for skips, so a plugin with few
programs passes with the cases it has; `--unsupported fail` makes those fail
instead, for a plugin meant to run everything. Catch2 exits with 4 when every
case skipped, which CTest reports as a skip. The sample plugin runs the suite
this way: the cases its `arange` and `copy` in int32 are enough for pass and
the rest skip.

## The backend surface

A plugin uses the part of the public headers made for it, and only a change
there touches plugins:

- the hardware layer, `include/rexlib/core/hardware/`: `device_backend`,
  `device`, `command_queue`, `memory_resource`, `memory_allocator`, `buffer`,
  `program` and the tokens and timelines of commands;
- `program_builder`, with `program_builder_registry` and
  `program_builder_registration`, and the operations and operand descriptors
  a builder reads, with the `program_cache` a builder keeps its resources
  in;
- what a command says of the contents of its inputs,
  `command::get_input_stamps`, with `operand_descriptor::set_content_stamp`
  and `has_contents_of` to ask it;
- `rule_program_builder`, the base for the builder of an operation declared
  by rules, with `rule_type_dispatch` and the core frame helpers of
  `core/layout/`, `core/dispatch/` and `core/operation/shape_rule/`;
- the geometry a plan is made of, in `core/layout/`: `joint_layout_builder`,
  the counters of `make_counter_layout` and the placement of an operand
  along some of its axes, `add_operand_along` and
  `add_displacement_along`; and in `core/dispatch/`,
  `reduction_layout_plan`, the layouts of a reduction,
  `reduce_map_layout_plan`, those of a reduction into statistics followed
  by a map, `scan_layout_plan`, those of a scan along one axis,
  `slice_insertion_layout_plan`, those of an insertion of slices, and
  `slice_matching_layout_plan`, those of a matching of slices;
- what is derived on the host from an EM parameter type, in
  `include/rexlib/em/parameters/`: `make_ctf_phase_coefficients`,
  `make_gridding_correction_factors` and `make_kaiser_bessel_table`;
- `plugin`, `REXLIB_DEFINE_PLUGIN` and `plugin_compatibility`;
- the service catalog: `service_catalog`, `device_service` and
  `program_service`;
- for programs that run on the CPU's device, `cpu_program` and
  `cpu_program_builder` of `include/rexlib/backends/cpu/`, with
  `cpu_command_queue` there: a device whose queue derives from it runs every
  program of the CPU, when that queue chooses;
- the portable code of `include/rexlib/backends/portable/`, which a
  backend's kernels may compile: the two marks, the helpers of `numerical/`
  and of `random/`, the functors and reducers of `programs/` and the
  point forms of `em/parameters/` (see
  [backend layout](backend-layout.md#portable-code)). A change to it
  rebuilds every backend that includes it, and changes what every backend
  computes.

The hardware layer is a contract for backends that do not exist yet. A
change to it has to be implementable on CUDA, Vulkan, Metal and OpenCL
alike, and says how each would do it. An abstraction of it that was made
general is not removed because nothing calls it yet.

What a backend supports is what its builders' `get_suitability` says:
`program_service::is_supported` answers from it without building, and its
answer is the one `build` acts on. So a builder reports `unsupported` for
every operand set its `build` cannot serve. It rejects no invalid argument:
`program_service::build` has the signature of the operation accept the
operands before it asks a builder to build (see
[operations](operations.md#which-arguments-it-takes)). `is_supported` does
not, so `get_suitability` may be asked about operands the operation rejects.

A change to it takes one of two forms, which its author chooses. Atomic: the
change, every plugin in the tree and the binding in one pull request, the
default for a small change. Expand and contract: one pull request adds the new
form beside the old, each plugin moves to it in a pull request of its own, and
a last one removes the old form, `main` valid at every step. An operation is
one pull request: its declaration, its CPU program, its functional API, its
binding and their tests; another backend adds its program when it is ready.

## Keeping what a program makes of an input

A program may transform an input before it uses it: copy it into memory of
its own, in the layout its kernels want. When the operation is launched many
times on an input that does not change, the transformation is made once.
What is kept, and whether anything is, is the backend's business: rexlib
says only whether the input holds what it held (see
[arrays and commands](arrays-and-commands.md#what-an-array-holds)).

- The command says what each input holds: `get_input_stamps` gives one
  stamp for each input buffer, always, and the stamp of no known contents
  where nothing is known. The queue of the backend hands them to its
  programs in its own way, as `cpu_program::execute` takes them.
- The program, when it is launched, copies the descriptor of the input it
  was built with, sets the stamp of this launch on the copy, and asks
  `has_contents_of` of it against the descriptor kept beside the transformed
  input. It transforms only on a no. It clears the kept descriptor before it
  transforms and sets it to the stamped copy after, so that a launch that
  fails leaves nothing standing for an input it does not match.
- So a program works the same built for one launch, as the eager dispatcher
  builds it, or once for many, as a pipeline does. Nothing about the
  contents is known at build: the descriptors a builder is given carry no
  stamp.
- What is kept lives where the backend wants: in the program, or in the
  `program_cache` the builder is given, under a key that names the device,
  when several programs are to share it. A backend bounds what it keeps by
  that key, one per device for instance: the cache bounds entries, not
  bytes, and what is kept stays after the array it came from is gone, until
  it is replaced, evicted or its owner is destroyed.
- What is kept is shared by the commands that use it, and the trackers of
  the arrays know nothing of it. The backend orders them itself: a command
  that reads it waits for the one that fills it, on whatever queue, and one
  that fills it for every reader still running.
- Scratch is requested before the launch decides, so the staging a
  transformation needs is requested at every launch or kept with the
  result.
- The contents of an array are known only while the library alone writes
  it. A test that wants a hit makes its operands with operations, as
  `arange` or an earlier output, and reads them through a const array: an
  array filled through `get_host_data` never gives one.

`sample_copy_program_builder.cpp`, `sample_copy_program.cpp`,
`sample_command_queue.cpp` and `sample_packed_input.hpp` of the sample
plugin are the template.
In the library, the CPU keeps the prepared forms of the volumes of the
central slices that way (`prepared_slice_volumes`): a `functor_program`
hands the stamps to a functor whose call takes them after its scratch.

## Writing a plugin

`tests/install/plugin` is the template, and each step below is a file of it:

1. A CMake project of its own that finds rexlib with `find_package(rexlib)`
   and builds a `MODULE` linked to `rexlib::rexlib`, with hidden visibility,
   so that only the two entry points are exported (`CMakeLists.txt`).
2. A class derived from `rexlib::plugin` with a name, a version and a
   `register_at` that registers its device backend at the catalog's
   `device_service` and hands its builders to the `program_service`
   (`sample_plugin.cpp`).
3. `REXLIB_DEFINE_PLUGIN` of that class, once, in one source
   (`plugin_hook.cpp`).
4. A backend of its own, if it runs on a device of its own: a
   `device_backend`, a `device`, a `command_queue` and a program type the
   queue runs (`sample_device_backend.cpp` and the files beside it).
5. Its program builders, each adding itself to a `program_builder_registry`
   the plugin owns through a `program_builder_registration`, and nothing else
   at namespace scope that calls into librexlib
   (`sample_arange_program_builder.cpp`). A builder derives from
   `rule_program_builder` over the base builder of the backend, which says
   which queues and operands the backend serves (`sample_program_builder.cpp`).
6. `rexlib_install_plugin(<target>)`, which installs it where rexlib looks
   for plugins, beside the library, with the RPATH back to it.
7. Built with the same C++ ABI as the rexlib it runs with, which the loader
   checks.

As a wheel, its `pyproject.toml` makes a package directory of its own the
install prefix, is tagged `py3` when it has no extension module, requires
`rexlib`, and declares its entry point in the group `rexlib.plugins`
(`pyproject.toml`). Its repair leaves librexlib out, and an RPATH to the
library of another wheel, such as NVIDIA's runtime for the CUDA plugin, is
`CMAKE_INSTALL_RPATH` in the `pyproject.toml`.

## Admission into the tree

A plugin lives in this repository if and only if hosted CI builds it on every
pull request, as a required check; its tests that need no device run there;
and at least two maintainers own it in `CODEOWNERS`. The bar is the same for
every plugin in the tree. What differs between backends, what CI can check of
them and how many operations they implement, is stated in their
documentation, not in CI. A backend that misses the bar lives in a repository
of its own and builds against the published rexlib; since a plugin is already
a project of its own, moving it in or out is a directory move and its CI
jobs.
