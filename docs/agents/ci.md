# Pull requests, continuous integration and releases

How a pull request is opened and what the workflows check.

## Pull requests

Whoever opens a pull request assigns it to themselves and gives it the label,
among the repository's own, that matches what it changes: `bug` for a fix,
`enhancement` for something new, `documentation` when only documentation
changes, and so on.

The description of a pull request, like an issue, is written in paragraphs
that the page wraps: no line is broken at 80 columns. A commit message is.

## Continuous integration

`.github/workflows/ci.yml` runs on every pull request and every push to
`main`, with no path filter: a change runs every job it could break. The jobs
run the preset commands a developer runs. They use public actions only, on
runner images named by version rather than `-latest`, and check the
repository out without keeping its credentials. Every job has a timeout, a
failed row of a matrix cancels the rest of it, as a fix reruns them all anyway,
and a newer push to a pull request cancels the run it supersedes; any other
run is grouped by its commit, so that a run on `main` is never cancelled nor,
while pending, replaced by a later one, as GitHub does within one group.

Every check that can fail gates the pull request, so that `main` is never
broken: no job is allowed to fail, none runs only after the merge unless it
only reports, and there is no merge queue. A new check is first tried as a
preset or as a CTest test, which a developer runs too, and becomes a step of
its own only when it cannot be either. A step uses what its tool offers, a
flag, a standard CMake module or a setting of `pyproject.toml`, before a
script written for it. A step is named and commented for what it produces,
never for the job that uses it.

A workflow names each action by its full version, and
`.github/workflows/actions.lock` locks that version, and what the action
itself uses, to a commit, which is what the runner runs. The lockfile is
written by `gh actions-lock`, an extension of the GitHub CLI
(`gh extension install github/gh-actions-lock`), and never by hand: a change
that adds an action or moves one to another version runs it again and
commits both files.

| Job | What it checks |
|---|---|
| One per platform and toolchain | Ubuntu 22.04 and 26.04 x86_64 with clang, Ubuntu 22.04 aarch64 with gcc, macOS 15 and 26 arm64 with Apple clang, Windows Server 2022 and 2025 x86_64 with MSVC, Windows 11 arm64 with MSVC, Windows Server 2025 x86_64 with MinGW. Each builds the `debug` preset with warnings as errors and runs every suite, the header check and the install test. All but MinGW also build the Python binding, with the newest Python, and run its tests. |
| Ubuntu 22.04 x86_64, clang, install; Ubuntu 22.04 aarch64, gcc, install | The library the CUDA jobs build the plugin against: the `release` preset, with the dependencies built from their submodules and no tests, installed without its debug information and kept as an artifact, so that the CUDA jobs start once it is ready rather than after the whole matrix |
| Ubuntu 26.04 x86_64, gcc, coverage, valgrind and SonarCloud | The `coverage` preset with the Python binding, with warnings as errors and the dependencies installed by vcpkg: the suites under valgrind, then the binding's under pytest-cov, then the CUDA plugin built against the installed library with coverage and tested, then the coverage, which gcovr and pytest-cov report in the log, and SonarCloud's analysis of the library, the binding and the plugin |
| Ubuntu 26.04 x86_64, clang, address and undefined behaviour sanitizers; thread sanitizer | The `sanitize` and `sanitize-thread` presets. These are the default build: the dependencies are built with rexlib from their submodules, and warnings do not fail it |
| Ubuntu 22.04 x86_64, gcc, minimum versions | The oldest versions rexlib supports, together, in the one job without presets: CMake 3.18.0 and the gcc of the oldest supported image; Release with warnings as errors, and the suites. Then the library is installed, and the Python binding is built alone against that install, with the oldest Python it supports, and tested |
| Ubuntu 24.04 x86_64, CUDA 12; Ubuntu 26.04 x86_64, CUDA 13; Ubuntu 24.04 aarch64, CUDA 13 | The CUDA plugin, built as a third party builds a plugin: against the library the install job made for its architecture, on a newer image and with another compiler, with warnings as errors, and tested. These jobs build no library of their own. The plugin's own dependencies are installed by vcpkg, but for CCCL, found in the checkout of its submodule. The toolkit's compiler, runtime and cuFFT come from NVIDIA's repository for the row's Ubuntu, pinned to the minor version. The CUDA 12 job builds the plugin with CMake 3.24.0, the oldest it supports. The runners have no GPU, so the tests that need one skip themselves |
| Ubuntu 26.04 x86_64, clang, CUDA 13, address and undefined behaviour sanitizers; thread sanitizer | The plugin's `sanitize` and `sanitize-thread` presets, against the library the x86_64 install job made: the plugin's default build, with its dependencies built from its own submodules, and its tests |
| Source distribution | `uv build --sdist`, kept for the wheel jobs to build from |
| Linux x86_64 and aarch64, macOS arm64, Windows x86_64 and arm64, wheels | cibuildwheel builds the `rexlib` wheels from the source distribution, as `pyproject.toml` sets it up: one per CPython before 3.12, one abi3 wheel for 3.12 and every later CPython, which abi3audit checks, and one per free-threaded CPython. Each is tested on every interpreter it serves: imported, then run through the Python suite but for the tests of the dummy plugins, which no wheel carries; the free-threaded 3.15 one, for which numpy publishes no wheel, by its import alone. The compiler cache carries the library from one interpreter's build to the next; on Linux, where the wheels are built in a container, the container runs the runner's ccache from `/host`. Each job then builds the install test's sample plugin as a wheel against the abi3 wheel, with Python 3.15 and without build isolation, and checks that the default catalog loads it |
| Linux x86_64 and aarch64, CUDA 12 and 13, wheel | cibuildwheel builds the CUDA plugin's wheel of each CUDA major, as `plugins/cuda/cuda12/` and `cuda13/` set it up, against the rexlib wheels of the run, and checks that the default catalog loads the plugin, which needs no GPU |
| ABI report, on pushes to `main` only | Report only: abidiff compares the exported symbols of librexlib in the Linux x86_64 abi3 wheel with those of the latest release's, in the job summary. It skips itself until a release carries that wheel, never fails, and the gate does not wait for it. The wheels carry no debug information, so a change of a class's layout goes unseen |
| Documentation | The `docs` preset; a Doxygen warning fails it |
| Lint | `gh actions-lock --verify`, which fails when the lockfile misses an action or a locked commit no longer verifies; then the `lint` preset, with the `lint` group installed: clang-tidy on the library's sources as they compile, every file git tracks against `.editorconfig`, and the Python files against ruff. The dependencies are installed, as in the jobs with warnings as errors |
| All checks | Fails unless every other job succeeded |

A toolchain that the supported runner images carry in more than one version is
built with the default of the oldest image and with that of the newest: gcc and
clang on Ubuntu 22.04 and 26.04, Apple clang on macOS 15 and 26, and MSVC on
Windows Server 2022 and 2025. MinGW, which ships no wheel, is built on Windows
Server 2025 alone. Each end has a row of its own unless another job builds it:
the gcc of Ubuntu 22.04 on x86_64 is the minimum versions job's, and the gcc of
Ubuntu 26.04 the coverage job's. The clang of Ubuntu 26.04 also builds the
sanitizer jobs and Lint. CUDA 12 builds on Ubuntu 24.04, and CUDA 13 on
Ubuntu 26.04 x86_64 and Ubuntu 24.04 aarch64.

Every job with warnings as errors, and Lint, builds against installed
dependencies, whose headers count as system headers, so that only rexlib's
warnings and findings fail it. vcpkg installs them into `.vcpkg/installed` of
the workspace, at the baseline `.github/vcpkg/vcpkg.json` names, for the
row's triplet (static libraries, with the dynamic C runtime on Windows), and
the `find_package` branch of each finds them, as a packager's would. The packages
it builds are kept in `.vcpkg/archives`. Both are inside the workspace, so
`.gitignore` names `.vcpkg`, which editorconfig-checker then skips, and the
coverage job's gcovr leaves it out.

The jobs that build the dependencies from their sources check the submodules
out with the repository (`submodules: true`), each at the depth of one
commit: the library's sanitizer jobs, Documentation, and the source
distribution, which carries them. The CUDA plugin's sanitizer jobs and wheels
check out the plugin's alone, `plugins/cuda/third_party`, so that a host the
library's dependencies come from cannot fail them. The jobs against installed
dependencies leave them out, but for the plugin's CCCL: no package manager
carries the release the plugin needs, so the jobs that build the plugin
check that one submodule out and name it with `CCCL_ROOT`, as the prefix of
an installed CCCL.

The coverage and valgrind job builds the `coverage` preset. It runs the suites
under valgrind with `ctest --test-dir build/coverage -T MemCheck`: the preset
registers one test per binary and gives valgrind the options that make a leak
of any kind, or any other error it reports, fail the test, except what
`tests/valgrind.supp` suppresses: the dynamic linker's records of a library
still loaded at exit, which every plugin a `plugin_manager` accepted is. Then
gcovr, from the `coverage` group, measures the coverage and prints its summary
in the log. Valgrind skips the binding's tests, so `ctest -L python` runs them
after it; under `REXLIB_ENABLE_COVERAGE` the build adds `--cov` to their
pytest, which prints the package's coverage and writes it to
`build/coverage/coverage-python.xml`. The library is then installed, without
the binding, whose install would run its stub generator, and the CUDA plugin is
built against it with its `coverage` preset and tested, without valgrind: the
plugin's sanitizer jobs check its memory. gcovr measures both builds, leaving
out the tests and the dependencies, and writes SonarQube's report beside its
summary.

SonarCloud's project `gigabit-clowns_rexlib` analyses the library, the
binding and the plugin, as `sonar-project.properties` sets it up, from the
end of the coverage job: on `main` and on pull requests from this repository,
since a fork's get no token. The job checks the whole history out, from
which SonarCloud tells new code from old. Its C and C++ analysis reads one
compilation database, so the job merges the library's and the plugin's into
`build/compile_commands.json`. Its quality gate is a required check beside
All checks. The binding's C++ is left out of the coverage, as no build
instruments it, and so is the plugin's code that only runs on a GPU, which
the runners lack.

A job is named by platform, toolchain and purpose, in that order, each left out
when it says nothing. A job that builds and tests on a runner names the
runner's operating system and version: `Ubuntu 22.04 x86_64, clang`,
`Ubuntu 26.04 x86_64, clang, thread sanitizer`,
`Windows Server 2022 x86_64, MSVC`. A compiler is never named by version, which
is the image's to choose. A job that builds wheels names the platform the
wheels are for, not the runner it builds them on: `Linux aarch64, wheels`,
`Linux x86_64, CUDA 12, wheel`. A job whose result does not depend on a
platform is named by its purpose alone: `Documentation`, `Lint`. A
build-and-test row names no purpose. Artifacts are named by content and
platform, `wheels-linux-x86_64` or `install-linux-aarch64`, so the job that
reads one does not repeat the runner image of the job that wrote it. Every
artifact is kept one day: only jobs of the same run read them, the release
included, which calls this workflow.

A `run` step reads the runner's values from the environment (`$RUNNER_TEMP`);
an action's `with`, which no shell expands, reads them from the context
(`${{ runner.temp }}`). Every `run` step uses bash, the workflow's default
shell, on Windows too.

The rows of a matrix differ by data, which a step reads (`if: matrix.msvc`,
`-DREXLIB_BUILD_PYTHON=${{ matrix.python != '' }}`), never by comparing a row's
name or preset; a build that runs other steps is a job of its own, as the
coverage one is. A job states its configuration once, in its
`env`, through the variables the tools read themselves: the compiler (`CC`,
`CXX`), ccache as CMake's compiler launcher (`CMAKE_C_COMPILER_LAUNCHER`,
`CMAKE_CXX_COMPILER_LAUNCHER`), vcpkg's triplets (`VCPKG_DEFAULT_TRIPLET`,
`VCPKG_DEFAULT_HOST_TRIPLET`) and the prefix of what it installs
(`CMAKE_PREFIX_PATH`); `VCPKG_BINARY_SOURCES` and the ccache settings are the
workflow's. A step that builds against an installed rexlib or CUDA names them
with `rexlib_ROOT`, `CUDAToolkit_ROOT`, `CUDACXX` and `CCCL_ROOT`. The steps are then plain
commands, written out in each job that runs them: no YAML anchors, which some
tools do not read, and no local composite actions, whose remote actions
`gh actions-lock` cannot lock.

MSVC builds through Ninja, which is what lets ccache cache it, with its debug
information embedded in each object for the same reason;
`ilammy/msvc-dev-cmd` sets up its environment.

A job that builds the Python binding takes uv from `astral-sh/setup-uv`, at
the version `[tool.uv] required-version` names, and the job's Python, in a
virtual environment that the later steps see. `uv sync --locked
--no-install-project` installs the `dev` group into it, exactly as
`uv.lock` pins it, and CMake's FindPython finds that interpreter first. The
Lint job takes uv the same way and installs the `lint` group alone, with
`--only-group`; the coverage job adds the `coverage` group to `dev`.

SonarCloud's quality gate fails on any duplicated line of new code, so what
two files would repeat is factored before it is pushed.

The branch rules require All checks and SonarCloud's quality gate. All checks
runs whatever happened before it, because a job that a failure skipped would
otherwise count as passed, and it keeps the names of matrix rows out of the
rules. "Require branches to be up to date before merging" is on, so two pull
requests that pass apart but fail together cannot both merge untested.

Each job keeps its compiler cache through `hendrikmuhs/ccache-action`, capped
at 500 MB unless the job sets another size, and cleared of what the job did not
use. The action installs its own ccache binary on every runner, the version its
pinned commit names, and reports the cache's hit rate in the job summary.

On Windows that install rests on a hack, to delete with its step once
`hendrikmuhs/ccache-action#487` is fixed. The action unpacks ccache's release
with the `unzip` of Git for Windows, which 2.56.1.windows.2 no longer ships,
and the runner images of December 2026 carry that Git. The step "Stand in for
the unzip that Git for Windows dropped" runs before the action in the two jobs
that have Windows rows and puts a script named `unzip` on the `PATH`. It
unpacks with Windows' own `tar` and refuses any call but
`unzip <archive> -d <directory>`, the action's, so a change in the action
fails in the script instead of unpacking something else. It names itself in
the log each time it is used.

The packages vcpkg builds are cached per runner image, compiler and triplet,
keyed on the image's version and its manifest; a new key starts from the newest
such cache, and vcpkg builds only what changed. setup-uv caches what uv
downloads, keyed on `uv.lock` and every `pyproject.toml`.

Only runs on `main` save caches, as the workflow's `SAVE_CACHES` says; every
other run restores them and saves none. A pull request therefore starts from
`main`'s caches at every push, and the repository's 10 GB hold one set, about
6 GB. A compiler cache is saved at the end of its job, under a new key each
time. The packages vcpkg built are saved once it has installed them, and
uv's cache at the end of a job that passed; a key saved once is never saved
again. After each run of CI on `main`, `.github/workflows/clean-up-caches.yml`
deletes every cache that a newer one of the same job has replaced, through the
organization's reusable workflow: the patterns `ccache-*`, `vcpkg-*` and
`setup-uv-*` with `by_stem`, which tells one job's caches from another's by
their keys. GitHub evicts what goes unused for a week, or the least recently
used beyond 10 GB, and an eviction makes a run slower, never wrong.

A key is built from the job's own values, never written out: the runner image
of `matrix.os`, the compiler of `CXX`, the vcpkg triplet of
`matrix.vcpkg-triplet`, and the preset or the job's name. A job moved to
another image or compiler gets caches of its own without a key being edited,
and the packages vcpkg built for the old one are never restored as if they were
for the new one. A job with a single configuration names its runner in a matrix
of one row, as `runs-on` can read only the matrix.

## Wheels

### The rexlib wheels

`ci.yml` builds them in the `wheels` jobs, one per platform, from the source
distribution the `sdist` job builds, so that every platform also checks that
the source distribution builds. cibuildwheel takes its
settings from `pyproject.toml`; the workflow adds the compiler cache and
`test-requirements.txt`, the `test` group with the hash of each file, which
the `sdist` job exports from `uv.lock` as an artifact of its own, so that the
release does not publish it. The tests install it with `--require-hashes
--only-binary :all:`.

A platform gets a wheel for each CPython older than 3.12, one abi3 wheel for
3.12 and every later CPython, and one for each free-threaded interpreter
cibuildwheel builds for, which from cibuildwheel 4 starts at 3.14.
cibuildwheel builds the abi3 one for 3.12, finds it compatible with each
later interpreter, tests it there instead of building again, and checks it
with `abi3audit`. The binding does not declare that it runs without the GIL,
so a free-threaded interpreter turns the GIL on when it imports it.

The wheel carries librexlib itself, put there by the library's install
rules, and every repair tool is told to leave it alone: `auditwheel
--exclude`, `delvewheel --exclude`, `delocate --ignore-missing-dependencies`.
Vendoring it would rename it under a hash-mangled SONAME, which breaks
`find_package` for plugin authors and the sibling directory the plugins are
discovered in. The namelink is excluded from the wheel instead, since a
wheel stores a symlink as another full copy.

musllinux is skipped: NVIDIA ships no CUDA for musl, so the CUDA plugin is
manylinux only and an Alpine install could never reach the GPU backend.
Alpine can still build from the source distribution.

The wheel jobs build with the setting `build-dir=build/{wheel_tag}`, which
is what lets the compiler cache work. scikit-build-core otherwise builds in a
temporary directory of its own, unrelated to the one the archive is unpacked
into, so the sources sit at a different place relative to the build directory
on every run and `CCACHE_BASEDIR` has nothing stable to rewrite against. The
value has to stay relative: scikit-build-core resolves it against the source
directory, and an absolute one would leave the sources where they were.

For the same reason cibuildwheel is given the source distribution unpacked
at the same path of the workspace in every run, not the archive itself, which
it would unpack into a new temporary directory each time. MSVC puts absolute
paths into what the cache hashes, so on Windows nothing an earlier run cached
would match, and the first wheel of every run would compile from scratch.

### The CUDA plugin's wheels

There is one distribution per CUDA major, `rexlib-cuda12` and
`rexlib-cuda13`, each with its `pyproject.toml` in `plugins/cuda/cuda12/` or
`cuda13/`, which builds the project one directory up
(`cmake.source-dir = ".."`). Both take their version from
`plugins/cuda/VERSION` and require `rexlib` of the same version,
and the root's extras `rexlib[cuda12]` and `rexlib[cuda13]` require them in
turn, on Linux only, the one system the wheels are built for, so that the
extras install nothing elsewhere instead of failing to resolve. uv's lock
declares the two extras conflicting, since both plugins are named
`rexlib-cuda`; pip installs both if asked, and the loader refuses the second.

A wheel is Python-agnostic (`wheel.py-api = "py3"`) and manylinux only, for
Linux x86_64 and aarch64. Its package directory, `rexlib_cuda12/` or
`rexlib_cuda13/`, is the install prefix, so the plugin lands in its
`lib/rexlib-plugins/`, and the entry point `rexlib-cuda` in the group
`rexlib.plugins` names it for the default catalog. `CMAKE_INSTALL_RPATH`
reaches the CUDA runtime and cuFFT of NVIDIA's wheels three levels up, in
`nvidia/cuda_runtime/lib` and `nvidia/cufft/lib` for 12 and in
`nvidia/cu13/lib`, which holds both, for 13, and auditwheel leaves librexlib,
libcudart and libcufft out of the wheel. libcufft needs nothing but the C
library and libgcc, so nothing of cuFFT's own dependencies, nvJitLink among
them, has to be reached.

cibuildwheel builds it once, with the newest CPython, in the manylinux image
after installing NVIDIA's compiler, runtime and cuFFT from its RHEL 8 repository with
EPEL, whose mirrors fail, disabled, and without build isolation against the
rexlib wheel of the same release, which `REXLIB_WHEELHOUSE` names. The runner's
ccache serves it, with the settings `environment-pass` lets into the container.
It is tested by loading the plugin through the default catalog, which needs no
GPU. `ci.yml` does this in its `cuda-wheels` jobs, with the rexlib wheels of
the run.

## Releases

A release is a tag `v<version>` on `main`, where `<version>` is what
`VERSION` holds; before 1.0, `plugins/cuda/VERSION` holds the same. Both are
bumped in a pull request, and once it is merged whoever releases pushes the
tag.

The tag starts `.github/workflows/release.yml`. It calls `ci.yml` whole, so a
release is built and tested by the jobs every pull request runs, and then:

- checks the tag against `VERSION`, `VERSION` against `plugins/cuda/VERSION`,
  and every wheel and the source distribution against that version, and stops
  on any difference;
- publishes the `rexlib`, `rexlib-cuda12` and `rexlib-cuda13` wheels and the
  source distribution to PyPI by trusted publishing, from the environment
  `pypi`, with no token stored, skipping a file PyPI already holds, so that
  a release whose upload failed partway runs again;
- creates the GitHub release, with notes GitHub generates from the pull
  requests merged since the last release and the distributions attached, which
  the ABI report compares against;
- once the distributions are on PyPI, deploys the documentation CI built to
  GitHub Pages, from the environment `github-pages`.

There is no changelog file: the notes of the GitHub release are the record
of what changed.

Run by hand (`workflow_dispatch`), it runs CI and checks the versions, and
publishes nothing: the dry run before a tag. GitHub offers it only for a
workflow on the default branch.
