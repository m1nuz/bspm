## [0.2.0] - Packages, tests and modules

Run `bspm test` to build and run the test executables in a project.
Try the [test report application](examples/test-report/README.md) to
restore three locked packages, import a named module and run both tests
offline. The [Windows and Linux x86-64 archives](README.md#install-a-release-binary)
include the CLI and license. Verify the matching SHA-256 file before
extracting the archive, then check that `bspm version` prints `bspm 0.2.0`.

### Upgrading from 0.1.1

Keep your existing manifest and lockfile. The CLI version and project
version are independent. New projects still start at `0.1.0`.

Source discovery now includes lowercase `.c` files. If a target's tree
also contains unrelated C programs, use [source filters](docs/usage.md#discover-sources)
to select the intended files. Install the matching C compiler for mixed
projects. The GCC backend needs GCC 15 or newer for modules and header
units. Ordinary projects can still use GCC 14.

### Added
- A [standalone test report application](examples/test-report/README.md)
  combines a named module, locked registry packages and two test targets.
- `bspm graph` identifies the targets that supply [modules across package
  dependencies](docs/packages.md#import-modules-across-packages).
- [Platform-specific target settings](docs/projects.md#platform-specific-linking)
  for Windows and Linux, with a [raylib example](docs/packages.md#link-raylib).
- [C17 source support](docs/usage.md#discover-sources) for mixed targets and
  library recipes, with a [zlib consumer](docs/packages.md#call-zlib-from-c).
- [`bspm test`](docs/projects.md#run-tests) builds and runs local
  `--test` executables. Select a named test or run all of them.
- [Header-only targets](docs/projects.md#header-only-targets) in projects
  and package recipes export include paths and public flags without
  compiling sources or creating an archive.
- The [JSON](docs/packages.md#use-a-header-only-package) and
  [GLM](docs/packages.md#expose-glm-through-a-library) examples consume
  header-only packages from the public registry.
- The [Catch2 walkthrough](docs/packages.md#run-a-catch2-test) runs a
  framework test alongside a plain C++ executable.
- A [logging example](docs/packages.md#share-fmt-with-spdlog) shares one
  fmt installation between the application and spdlog.

### Changed
- Reject a module interface that duplicates a dependency's module name
  during planning, before the two interfaces can share a compiler cache.
- The optimized [module example](examples/module-dependencies) avoids
  a GCC 15.2 internal compiler error on Ubuntu.
- MSVC builds default to [UTF-8](docs/usage.md#choose-a-compiler-and-build-mode)
  for source and execution so fmt can compile on Windows. Explicit
  charset flags take precedence.
- Package header checks resolve symbolic links and Windows short paths
  before checking that exported directories stay inside the source tree.

## [0.1.1] - Downloadable binaries and portable starter projects

Install the [Windows or Linux x86-64 binary](README.md#install-a-release-binary)
and verify its checksum before extracting it. You still need a C++ compiler
to build projects. Run `bspm version` to confirm `bspm 0.1.1`, then try
the [quick start](README.md#quick-start).

### Upgrading from 0.1.0

Existing manifests and lockfiles need no changes. If an older starter
fails on `import <print>;`, replace it with `#include <print>` or use
`#include <iostream>` and `std::cout` like the new starter. Running
`bspm init` again preserves existing source files.

### Added
- Windows ZIP and Linux tar.gz archives include the CLI and license.
  Each archive has a separate SHA-256 checksum. CI tests both downloads
  on fresh runners before attaching them to a published GitHub release.
- Run [`bspm doctor -v`](docs/usage.md#troubleshoot-compiler-errors) to
  see the compiler version and check standard library module sources.
  Build failures now identify missing tools and suggest fixes for
  unsupported GCC module flags and missing standard module sources.
- Add a [bug report form](.github/ISSUE_TEMPLATE/bug_report.yml) with
  reproduction steps and optional compiler diagnostics.

### Fixed
- Both `bspm init` layouts now print `Hello, world!` without requiring
  header units.

## [0.1.0] - First public preview

This preview brings source packages to folder builds and configured
projects. Run `bspm init hello`, then `bspm add fmt -C hello` to try the
registry. Commit `bspm.manifest` and `bspm.lock` so another checkout can
restore the same sources and recipes with `bspm install --locked`.

### Upgrading

- Move requirements from `bspm.deps` into `bspm.manifest` and remove the
  retired file. Configured targets must declare their package dependencies
  with `--depends`. Follow the [migration guide](docs/packages.md#check-project-compatibility).
- Keep the old lock. Verify it against the pinned registry before running
  `bspm lock --migrate`. Earlier BSPM versions cannot read format 2.
  Refresh old Git caches with `bspm install --locked` before working offline.

### Known limitations

- Building BSPM needs C++23 library support for `<format>` and `<print>`.
  The generated program also needs header units. With Clang 20.1.8 and
  Windows SDK 10.0.26100.0, use `#include <print>` in place of
  `import <print>;` if the SDK's `wchar.h` fails to precompile.
- Linux CI covers ordinary compilation and the fmt consumer. Named
  modules and header units depend on the compiler and standard library.
- Packages use pinned Git sources. Binary packages, archive sources and
  source exports containing symbolic links are unsupported.

### Added
- An opt-in `--fmt-consumer` smoke test that builds and runs the locked fmt example in the Ubuntu GCC and Clang jobs.
- A single `bspm.manifest` with package identity, version, optional registry and `require` entries.
- [Migration instructions](docs/packages.md#check-project-compatibility) for retired `bspm.deps` files and older manifests.
- Deterministic `bspm.lock` generation that pins the registry commit, package recipe revisions, and source commits.
- `bspm resolve` and `bspm lock` with explicit migration of legacy pins to format 2.
- Offline source restore and optional `install --prebuild` for each compiler and mode.
- `bspm publish` for staging and previewing new package versions in a local registry with optional baseline updates.
- Public compile and link flags, private flag aliases and per-source MSVC dependency reports.
- Versioned parallel build state with subsecond Windows file times and recovery after failed builds.
- Full and package-scoped `bspm update` operations with atomic lockfile replacement.
- Transactional `bspm add` and `bspm remove` commands that preserve manifest comments and roll back failed resolutions.
- Registry and source build recipes imported as namespaced `package::target` dependencies.
- Package `default-target` and `export-target` metadata, including concise `@package` dependencies and private recipe targets.
- Package default-target inference from the build recipe when metadata does not override it.
- Package commands and package-aware builds for simple single-folder projects without `bspm.build`.
- Semantic-version constraints with exact, caret, tilde, and comparator-intersection syntax.
- Deterministic highest-compatible dependency solving with backtracking and dependency-chain conflict diagnostics.
- Read-only `bspm search`, `bspm info`, and `bspm outdated` registry inspection commands.
- `bspm package validate` and `bspm registry validate` for local authoring checks and registry CI.
- Git source caching under `.bspm/packages` and baseline resolution from `baseline.bspm`.
- `.gitignore` scaffolding for generated `build/` and `.bspm/` caches.
- `--public-include` usage requirements propagated transitively to consuming targets.
- Backslash line continuations in `bspm.build` and registry recipes.
- C++ source discovery for `.cc`, `.cxx`, and `.c++`, plus `.ixx` and `.mpp` module interfaces.
- Offline smoke coverage for registry resolution, source checkout, packaged C++ modules, public includes, compilation databases, and linking.

### Fixed
- Stopped `bspm doctor -c msvc` from reporting a missing `VsDevCmd.bat` when the Visual Studio developer shell is already active.
- Fixed Clang header-unit paths on Windows. Precompilation and imports now agree on cache paths for nested headers, spaces and filename extensions.
- Stopped passing `-fmodules` to ordinary GCC targets so GCC 14 can build the fmt consumer.
- Kept source extensions in object and dependency filenames so `part.cc` and `part.cpp` can build together, including in published libraries.
- Isolated the outputs and incremental state of targets sharing a source folder. Cleaning one target preserves its siblings.
- Fixed `run` launching another program when the executable for a named or default target was missing.
- Fixed stale GCC and Clang builds after changes to generated headers in the active build directory.
- Verified Git registry inputs before caching Git format 1 builds, including dry runs and editor commands.
- Selected package outputs using each consumer's compiler and build mode. Application source filters, output names and target types stay local.
- Initialized the current directory when `init` receives no path.
- Checked Windows import libraries when reusing Clang and MSVC shared packages.

## [0.0.6] - 2026-08-12

### Added
- `bspm doctor` to report local compiler and linker tool availability.
- `bspm graph` to inspect discovered targets, source units, module declarations, and imports without compiling.
- `bspm build --explain` to print the discovered source/module graph before building.
- `bspm compile-commands` to write `compile_commands.json` for folder targets and projects.
- Parallel compilation for independent source files through `-j` and `--jobs`.
- User-supplied build and discovery options: `--source`, `--exclude`, `--include`, `--define`, `--cxxflag`, and `--ldflag`.
- Smoke coverage for CLI basics, dry-run plans, graph output, compiler selection, custom build options, and parallel builds.

### Changed
- GCC header-unit artifacts are now reused by incremental builds and invalidated when their compile command changes.
- GCC and Clang incremental rebuilds now track compiler depfiles for included headers.
- Parallel builds now compile independent importable module units by dependency level.
- Improved module discovery, dependency sorting, and project build planning used by both `build` and `graph`.
- Expanded README coverage for diagnostics, graph inspection, parallel builds, and custom build options.

## [0.0.5] - 2026-05-15

### Added
- Optional `bspm.build` project configuration with `project`, `default`, `common`, and `target` entries.
- Multi-target project builds with dependency ordering and `build`, `run`, and `clean` support for default targets, named targets, and `all`.
- `bspm init <dir> --project` scaffold for configured projects.
- Example project configuration with library and application targets.

## [0.0.4] - 2026-05-15

### Added
- Static library and shared library target modes through `--lib` and `--shared`.
- Recursive source discovery for nested target layouts.

### Changed
- Moved generated files into compiler/profile-specific build directories.
- Improved target output naming for binaries, static libraries, and shared libraries.

## [0.0.3] - 2026-05-15

### Added
- Build options for compiler selection, output names, target types, debug/release modes, dry runs, and verbose output.
- Command-specific help for `build`, `run`, `clean`, `init`, and `version`.

## [0.0.2] - 2025-02-06

### Changed
- use std::print/std::println

### Removed
- CMake build
- fmt dependency
- cxxopts dependency
- nlohmann/json dependency
