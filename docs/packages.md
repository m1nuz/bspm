# Using packages

[Documentation index](README.md) · [Registry authoring](registries.md)

## Table of contents

- [Add a package to a folder project](#add-a-package-to-a-folder-project)
- [Use packages in configured projects](#use-packages-in-configured-projects)
- [Import modules across packages](#import-modules-across-packages)
- [Use a header-only package](#use-a-header-only-package)
- [Expose GLM through a library](#expose-glm-through-a-library)
- [Share fmt with spdlog](#share-fmt-with-spdlog)
- [Run a Catch2 test](#run-a-catch2-test)
- [Call zlib from C++](#call-zlib-from-c)
- [Link raylib](#link-raylib)
- [Declare requirements and version constraints](#declare-requirements-and-version-constraints)
- [Choose a registry](#choose-a-registry)
- [Inspect a solution without installing](#inspect-a-solution-without-installing)
- [Check project compatibility](#check-project-compatibility)
- [Verify and migrate a lockfile](#verify-and-migrate-a-lockfile)
- [Install and lock dependencies](#install-and-lock-dependencies)
- [Install offline](#install-offline)
- [Update and remove packages](#update-and-remove-packages)
- [Search and inspect packages](#search-and-inspect-packages)
- [Resolution and caches](#resolution-and-caches)

## Add a package to a folder project

Both simple folders and configured projects can consume source packages from
the central [bspm registry](https://github.com/m1nuz/bspm-registry) or a local
registry. Git is required when fetching a registry or package source.

Create a project and add a dependency:

```console
bspm init hello-fmt
cd hello-fmt
bspm add fmt
bspm build
bspm run
```

`add` writes the requirement to `bspm.manifest` and resolves its dependencies.
For a project without `bspm.build`, every direct requirement is attached to
an implicit `app` target through the package's default target. You can then
use the package's headers or modules in your source. The
[simple example](../examples/simple) demonstrates this with `fmt::format`.

The implicit application covers the whole project folder and excludes
`.bspm/` from source discovery.

## Use packages in configured projects

Configured projects choose package dependencies per target. Declare a
requirement in `bspm.manifest`.

```text
format 1
package demo
version 0.1.0

require fmt 12.2.0#0
```

Then reference the package from `bspm.build`:

```text
project demo
default app

target app app --bin -o demo --depends @fmt
```

`@fmt` selects the package's default target. Use the explicit namespaced form
`fmt::fmt` to select a particular exported target:

```text
target app app --bin -o demo --depends fmt::fmt
```

These are alternative target definitions. Package defaults and exports are
defined by the [package recipe and metadata](registries.md#defaults-and-exported-targets).

From the configured project root:

```console
bspm install
bspm build app
bspm run app
```

See the [registry-package example](../examples/registry-package) for a complete
application using an exact fmt package version.

## Import modules across packages

Package names select targets. C++ imports use the module names declared
in the sources. The [smoke test](../tests/smoke.py) builds this example
using two temporary local packages, `basis` and `calc`.

The `basis` package builds `basis.cppm` as a static library.

```cpp
export module demo.basis;
export constexpr int seed() { return 40; }
```

The `calc` package record declares `require basis ^1.0.0`. Its recipe
selects the default target of `basis` as a dependency.

```text
target core . --lib -o calc --source calc.cppm --depends @basis
```

In `calc.cppm`, re-export the provider so application code can call
`seed()` as well as `total()`.

```cpp
export module demo.calc;
export import demo.basis;
export int total() { return seed() + 2; }
```

The application needs only `require calc` in its manifest and
`target app app --depends @calc` in its build file. Its `app/main.cpp`
can use both functions with a single import.

```cpp
import demo.calc;
int main() { return total() == seed() + 2 ? 0 : 1; }
```

After installation, `bspm graph app --locked --offline` lists the order
`basis::core calc::core app`. Under `app`, the `module provider` lines show
both available modules. The per-file `module imports` line shows only
`demo.calc`. Each module name must have a single provider in that
dependency chain. Put each declaration and import on its own line.

## Use a header-only package

The [JSON example](../examples/registry-json) requires a build of BSPM
with [header-only targets](projects.md#header-only-targets) and a registry
checkout containing `nlohmann-json 3.12.0#0`. BSPM 0.1.1 predates this
syntax. From the BSPM repository, use a committed copy of that registry
at `../bspm-registry` for the first install.

```console
bspm lock -C examples/registry-json --registry ../bspm-registry
bspm install -C examples/registry-json --locked --registry ../bspm-registry
bspm build examples/registry-json --locked --offline
bspm run examples/registry-json
```

The app includes `<nlohmann/json.hpp>` and prints `registry-json: 42`.
The manifest supplies `require nlohmann-json 3.12.0#0`. In a configured
project add `--depends @nlohmann-json` or `--depends nlohmann-json::json`
to the consuming target as well. An offline prebuild can record a package
receipt without creating an empty archive.

## Expose GLM through a library

The [GLM example](../examples/registry-glm) declares `require glm 1.0.3#0`
in its manifest. The `geometry` library uses GLM types in its public header.
The application depends only on `geometry` and inherits both include paths.

```text
target geometry geometry --lib -o geometry --public-include include --depends @glm
target app app --bin -o registry-glm --depends geometry
```

From the BSPM checkout, use a [source build](../README.md#build-from-source)
with header-only support to install the [published GLM package](https://github.com/m1nuz/bspm-registry/tree/80edaf7f5aa353b860290b10160a414811fd2bc9/packages/glm/1.0.3).

```console
bspm install -C examples/registry-glm
bspm build examples/registry-glm --project --locked --offline
cd examples/registry-glm
bspm run
```

The program prints `registry-glm: 42`. Only `geometry` needs an archive.
The GLM package exports headers and compiles no sources.

## Share fmt with spdlog

The [logging example](../examples/registry-spdlog) uses `fmt` directly
and through `spdlog`. From the BSPM checkout, install `spdlog 1.17.0#0`
from the public registry, then build offline. For MSVC, use a
[source build](../README.md#build-from-source) with the
[UTF-8 default](usage.md#choose-a-compiler-and-build-mode) added after 0.1.1.

```console
bspm install -C examples/registry-spdlog
bspm build examples/registry-spdlog --project --locked --offline
cd examples/registry-spdlog
bspm run
```

Expect `registry-spdlog: 42`. The app pins `fmt 12.2.0#0`, which
satisfies the recipe's `^12.2.0` constraint. Look for a single
`package fmt` entry in `bspm.lock`. The recipe exports its external
fmt settings to consumers, so the app needs no extra compiler flags.

## Run a Catch2 test

Use [BSPM 699bc9d](https://github.com/m1nuz/bspm/commit/699bc9d5f2d086694d75218382c28cb2b7b91c4b)
or later for `bspm test`. The public registry provides
[`catch2 3.16.1#0`](https://github.com/m1nuz/bspm-registry/tree/e32ef7387e3c0193d1fb9924bcf8ee545ecfdbaf/packages/catch2/3.16.1).
Start with a copy of
[`examples/tests`](../examples/tests) and keep its plain C++ test.
Create `bspm.manifest` in the copy.

```text
format 1
package arithmetic
version 0.1.0
require catch2
```

Append a second executable to `bspm.build`. Only this target links Catch2.

```text
target catch-tests checks --test --depends math --depends @catch2
```

Create `checks/add.cpp`. The package provides the combined header and
the test program's `main` function.

```cpp
#include <catch_amalgamated.hpp>
#include "math.hpp"

TEST_CASE("adding a negative number") {
    REQUIRE(add(45, -3) == 42);
}
```

From the project copy, install Catch2 once and run the tests offline.

```console
bspm install
bspm test --locked --offline
bspm test catch-tests --locked --offline
```

The first [test run](projects.md#run-tests) should report two passing
executables. The second should run only `catch-tests`.

## Call zlib from C++

The [zlib example](../examples/registry-zlib) needs a CLI built from
source with [C17 support](usage.md#discover-sources) and a registry
containing `zlib 1.4.0#0`. From the BSPM checkout, install the package
once, then build offline.

```console
bspm install -C examples/registry-zlib
bspm build examples/registry-zlib --locked --offline
bspm run examples/registry-zlib
```

The C++ program compresses a buffer, decompresses it, compares every
byte and prints `registry-zlib: 1.4`. The registry records upstream
version `1.4` as `1.4.0` to supply the patch component.

## Link raylib

The [raylib example](../examples/registry-raylib) uses the desktop
GLFW backend with OpenGL 3.3. It checks a pixel in a CPU image without
opening a window. The recipe selects [system libraries](projects.md#platform-specific-linking)
for Windows or Linux and uses raylib's bundled GLFW.

Use a source build with platform-specific linking and a registry
containing `raylib 6.2.0#0`. The 0.1.1 binaries predate these options.
On Windows use MinGW-w64 or a Visual Studio environment with the Windows
SDK. On Ubuntu install the X11 and OpenGL development packages first.

```sh
sudo apt-get install libgl-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev
```

From the BSPM checkout, install from the public registry and build offline.

```console
bspm install -C examples/registry-raylib
bspm build examples/registry-raylib --locked --offline
bspm run examples/registry-raylib
```

Expect `registry-raylib: 42`. The program exercises the linked core
and image functions. A real window requires a display and graphics driver.

## Declare requirements and version constraints

Start `bspm.manifest` with `format 1`. Supply one `package` name and one
exact `version`. Use one `require` line per direct dependency. A project
cannot require itself. `init` and the first `add` in an empty folder derive
the package name from the folder, replacing spaces and other unsupported
characters with `-`. The initial version is `0.1.0`.
Choose the constraint that matches your intended update policy:

| Requirement | Selection |
| --- | --- |
| `require fmt` | Registry baseline exactly |
| `require fmt *` | Newest compatible stable release |
| `require fmt 12.2.0` | Exact upstream version |
| `require fmt 12.2.0#0` | Exact upstream version and package recipe revision |
| `require fmt ^12.0.0` | Compatible releases from `12.0.0` up to, but excluding, `13.0.0` |
| `require fmt ~12.2.0` | Releases from `12.2.0` up to, but excluding, `12.3.0` |
| `require spdlog >=1.14.0 <2.0.0` | Both comparisons must hold. A comma also works, as in `>=1.14.0,<2.0.0`. |

The fmt rows are alternatives; do not declare the same package more than
once. Versions use SemVer `major.minor.patch`, including prerelease and build
identifiers. Supported comparisons are `<`, `<=`, `>`, and `>=`; package
metadata uses the same syntax for transitive requirements.

When adding a new requirement from the CLI, quote a compound constraint so
the shell passes it as one argument:

```console
bspm add spdlog ">=1.14.0 <2.0.0"
```

For example, a new fmt requirement can instead be added with
`bspm add fmt ^12.0.0` or `bspm add fmt 12.2.0#0`.

An omitted constraint selects the registry baseline rather than the latest
version. Exact pins remain fixed during updates. To change an existing
requirement's constraint, edit `bspm.manifest` and run `bspm update`.

## Choose a registry

By default, `bspm` uses the central registry. To use another Git registry or
a local registry checkout, place one `registry` directive before the
requirements in `bspm.manifest`:

```text
format 1
package demo
version 0.1.0
registry ../my-registry
require answer 1.0.0#0
```

Relative registry paths are resolved from the project root. Use double quotes
around paths containing spaces. A `#` begins a comment at the start of a
token, so `1.0.0#0` remains a single version token.

After changing registries, use a full `bspm update` to resolve against the new
registry and rewrite the lockfile.

## Inspect a solution without installing

Use a local registry directory to see the selected versions, source commits
and dependency edges in dependency-first order.

```console
bspm resolve examples/simple --registry ../bspm-registry
bspm resolve -C path/to/project --registry path/to/registry
```

An explicit registry path is relative to the working directory. Omit
`--registry` when `bspm.manifest` already names a local directory relative to
the project. This command never downloads a registry or package, creates
a cache, compiles code or writes a lockfile. Add `--locked` to require
an existing lock. If it pins a Git revision, supply a local checkout at
that commit. BSPM also checks package and source pins.

Inspection checks the presence of selected registry recipes. Use
[`package validate`](registries.md#validate-packages-and-registries)
to restore sources and check the targets defined by a recipe.

## Check project compatibility

### Move an existing project to one manifest

1. Keep the existing `package` and `version` in `bspm.manifest`. If you
   only have `bspm.deps`, create `bspm.manifest` with `format 1`, a package
   name and a version as shown [above](#use-packages-in-configured-projects).
2. Move any `registry` and `require` lines from `bspm.deps` into the manifest.
   Change old `dependency` lines to `require`. Resolve duplicate requests,
   check comments and remove `bspm.deps` when the transfer is complete.
   BSPM stops if it finds the retired file, even alongside a valid manifest.
3. In `bspm.build` and publishing recipes, add `--depends @name` or
   `--depends name::target` to each target that needs a package. Older
   manifests applied packages to all targets. Single-folder apps still
   attach each direct package automatically.
4. Keep `bspm.lock`. Run the [verification and migration commands](#verify-and-migrate-a-lockfile)
   against the matching registry before building. Migration checks the
   pins and changes only the lock. It does not edit the manifest or targets.
5. Run `bspm install --locked` to populate the cache. Add `--prebuild` to
   compile dependencies immediately. Otherwise `build` compiles them on demand.

If a lock is missing its manifest, restore the original project files before
converting. A malformed lock blocks updates. A nonempty `.dependencies` file
requires manual review. Use regular files for the manifest and lock.

## Verify and migrate a lockfile

Use a local registry for these commands. Omit `--registry` when a local
directory is already configured in `bspm.manifest`.

| Command | Behavior |
| --- | --- |
| `bspm lock` | Create a missing format 2 lock or verify the existing file without rewriting it. |
| `bspm lock --check` | Require an existing lock and verify it without writing files. |
| `bspm lock --migrate` | Verify and convert legacy pins, including anonymous format 2 locks and locks without a registry source. A current lock is only checked. |
| `bspm lock --update` | Resolve against current releases and write a new or refreshed format 2 lock. Migrate a legacy file first. |

Older BSPM versions cannot read format 2. Keep a version-controlled copy
of your original lock. To convert a project, compare the two resolution
reports and review the file change before committing.

```console
bspm resolve --locked --registry ../my-registry
bspm lock --migrate --registry ../my-registry
bspm lock --check --registry ../my-registry
bspm resolve --locked --registry ../my-registry
```

Migration preserves exact versions, package revisions and source commits.
Format 2 also records the registry name, normalized requests, dependency
edges, source locations and build recipes. A Git registry must contain
the selected records and recipes at the pinned revision. A directory
without Git is recorded as a local snapshot. For installation
from a snapshot, configure its directory in `bspm.manifest` before locking.

BSPM checks registry recipe fingerprints with LF and CRLF treated alike.
For a source-owned recipe, it checks the path and source commit, then
opens the recipe during installation. A failed check or replacement
leaves the old lock in place. An existing `.bspm.lock.tmp` directory
blocks writing. Check for a running writer before cleaning up an
interrupted operation.

## Install and lock dependencies

Installation restores package sources by default.
Add `--prebuild` to compile package targets used by the project, including
their prerequisites. The application itself is built by `bspm build`.

```console
bspm install
bspm install -C path/to/project
bspm install --locked -C path/to/project
bspm install --prebuild -c clang++ --release -C path/to/project
```

With an existing `bspm.lock`, `install` restores and validates the locked
revisions exactly. Without a lockfile, it refreshes the registry, resolves
`bspm.manifest`, and creates the lockfile. `build`, `graph` and
`compile-commands` can also restore packages during planning.

For configured projects, `build`, `graph` and `compile-commands` apply
settings from `common`, then the target, then the command line. Imported
packages use the consumer's compiler and mode. Different targets can use
debug and release outputs of the same package in one `build all`. A
package keeps its own sources, flags, target type and output name.
Pass `--offline` to build with previously restored inputs when disconnected.

Use `--locked` on `install`, `build`, `graph` or `compile-commands` to fail
when the lock is missing or stale. These commands may still fetch pinned
sources. Updates preserve a Git format 1 lock until
you run `lock --migrate`. Commit
`bspm.manifest` and `bspm.lock`, and ignore `.bspm/` and generated `build/`
directories. New projects receive ignore rules automatically; `init` waits
for successful dependency resolution before creating `bspm.lock`.

## Install offline

Provide a local registry and Git checkouts named after the packages. For
example, `../mirrors/fmt` must contain the source commit selected for
`fmt`. Include a checkout for each transitive package as well. The export
reads the pinned commit and leaves staged and unstaged changes alone.
Use trusted registries and source trees. A prebuild compiles third-party code.

```console
bspm install --offline --registry ../my-registry --source-dir ../mirrors
bspm install --offline --locked
bspm build --offline --locked
```

The first command can create a missing lock. The other two require it.
Supply `--source-dir` relative to the current working directory. With no
explicit source directory, BSPM can use a registry record pointing to a
local Git checkout or an existing package checkout. An offline miss fails
without fetching. A completed snapshot can supply the registry and sources
when the original checkout is unavailable. Use `--offline` on `graph` and
`compile-commands` to apply the same rule to build planning.

## Update and remove packages

Refresh all dependencies or only one direct package and its transitive
dependency closure:

```console
bspm update
bspm update fmt
bspm update fmt -C path/to/project
```

A full update reconsiders every dependency. A named update chooses the newest
compatible versions within the named package's dependency closure, preserves
unrelated locked packages, and moves the registry pin forward. All updates
respect the requirements in `bspm.manifest`, including exact version pins.

For example, a registry can change the recipe for the same upstream
release from `12.2.0#0` to `12.2.0#1`. With `require fmt` and a Git
lock for `#0`, `bspm install --locked` restores the old recipe even in
a fresh checkout. Run `bspm update fmt` to adopt the new baseline. If
the manifest explicitly requires `12.2.0#0`, edit that requirement first.

Add or remove requirements from another directory:

```console
bspm add fmt -C path/to/project
bspm remove fmt -C path/to/project
```

`add` preserves the existing manifest and appends one requirement. `remove`
deletes the matching logical `require` directive and prunes packages that
are no longer reachable. For a configured project, remove its `--depends`
references to the package before running `bspm remove`.

Both commands update `bspm.manifest` and `bspm.lock` transactionally. A resolution
or project-validation failure restores the manifest and leaves the previous
lock unchanged.

## Search and inspect packages

Inspect the registry selected by the project's `bspm.manifest`, falling back to
the central registry:

```console
bspm search
bspm search format
bspm info fmt
bspm outdated
bspm outdated -C path/to/project
```

| Command | Shows |
| --- | --- |
| `search [query]` | Case-insensitive package-name matches, registry baseline, newest stable version, and current lock |
| `info <package>` | Every available version, its source, build recipe, exported targets, and requirements |
| `outdated` | Current lock, newest compatible whole-graph solution, and newest stable registry version |

These commands leave `bspm.manifest` and `bspm.lock` unchanged. `outdated` refreshes
the registry cache for its comparison. Its compatible and latest columns
help distinguish upgrades allowed by the current constraints from releases
that require changing a constraint.

## Resolution and caches

`bspm` resolves one compatible version per package, preferring newer compatible
versions and backtracking when transitive constraints conflict. It validates
`package.bspm`, checks out the full Git `source-revision`, and imports either
the source-owned or registry-owned build recipe into the project graph.

| Directory | Contents |
| --- | --- |
| `.bspm/packages/` | Git checkouts for remote sources and earlier installations |
| `.bspm/registry/` | Cached remote registry |
| `.bspm/v1/<graph>/inputs/` | Pinned source exports and selected registry records and recipes |
| `.bspm/v1/<graph>/out/<profile>/` | Per-target outputs and the prebuild receipt `installed.bspm` |

BSPM checks selected Git registry files against the pinned commit before
restoring a graph, including during dry runs. Older Git format 1 caches
may contain unverified recipes. Run `bspm install --locked` with the pinned
registry available once before using those projects offline again. The
lockfile stays unchanged.

On Windows, Clang and MSVC shared packages need both the DLL and its
import library. If either is missing or modified, repeat `bspm install --prebuild`
with the same compiler and mode to rebuild the package.

The cache checks file fingerprints for accidental edits. A modified input
snapshot blocks reuse. Remove the affected graph directory and reinstall
from trusted inputs. Exported trees with symbolic links are unsupported.
Cleaning the consumer preserves package caches.
Archive sources and binary packages are not yet implemented.
