# bspm

[![build](https://github.com/m1nuz/bspm/actions/workflows/smoke.yml/badge.svg?event=push)](https://github.com/m1nuz/bspm/actions/workflows/smoke.yml)

An experimental, single-file tool for building C++ projects with modules.

`bspm` is dependency-free: compile [`bspm.cpp`](bspm.cpp) with a C++23 compiler
and use the resulting executable. Build a folder directly, add an optional
`bspm.build` file for multiple targets, or consume registry packages with
[`bspm.manifest`](docs/packages.md).

## Table of contents

- [Features](#features)
- [Build from source](#build-from-source)
- [Quick start](#quick-start)
- [Documentation](#documentation)
- [Examples](#examples)
- [Development and tests](#development-and-tests)
- [License](#license)

## Features

- Recursive source discovery, C++ modules and partitions, and header units.
- Executable, static library, and shared library targets with GCC, Clang, or MSVC.
- Debug and release profiles, incremental rebuilds, and parallel compilation.
- Optional multi-target projects with module, library, and public include dependencies.
- Source packages from Git registries, version constraints, and reproducible lockfiles.
- [Offline installation and package prebuilds](docs/packages.md#install-offline) for folder and configured projects.
- [Local publishing](docs/registries.md#publish-a-version) with a preview and optional baseline updates.
- Build graph inspection, compiler diagnostics, and compilation databases for editors.

## Build from source

Use a C++23 compiler and standard library with support for `<print>` and
`<format>`. Module and standard-library import support also depends on the
toolchain used to build your projects. Git is needed when fetching registry
packages; Python is needed only to run the smoke tests.

From the repository root, choose one build command.

With GCC:

```console
g++ -std=c++23 -Wpedantic -Wall -Wextra -Werror bspm.cpp -O2 -lstdc++exp -o bspm
```

On Windows, use `-o bspm.exe` instead of `-o bspm`.

With Clang:

```console
clang++ -std=c++23 -Wpedantic -Wall -Wextra -Werror bspm.cpp -O2 -o bspm
```

With MSVC, run this in a Visual Studio Developer terminal, or after running
`VsDevCmd.bat`:

```console
cl /std:c++latest /EHsc /nologo bspm.cpp /Febspm.exe
```

Put the executable in a directory on your `PATH` to use `bspm` as shown below.
To invoke it directly from the repository root, use `./bspm` on Unix-like
systems or `.\bspm.exe` in PowerShell.

## Quick start

Create, build, and run a folder project:

```console
bspm doctor
bspm init hello
bspm build hello
bspm run hello
```

The generated program prints `Hello, world!`. It uses `import <print>;`, so
your compiler and standard library need header-unit support. Builds default
to GCC and debug mode; select another compiler with `-c clang++` or `-c msvc`.

If Clang reports a header-unit error in the Windows SDK's `wchar.h`,
replace `import <print>;` with `#include <print>` in the generated source
and rebuild. See [module support](docs/usage.md#use-c-modules) and the
[release notes](CHANGELOG.md) for known limitations.

`init` creates the source file, a manifest with the folder name and version `0.1.0`, and ignore rules:

```text
hello/
├── .gitignore
├── bspm.manifest
└── main.cpp
```

For a project with named targets, create a starter configuration:

```console
bspm init hello-project --project
cd hello-project
bspm build
bspm run
```

This adds `bspm.build` and places the program in `app/main.cpp`. See the
[usage guide](docs/usage.md) for build options and the
[project guide](docs/projects.md) for adding library targets.

## Documentation

Start with the [documentation index](docs/README.md), or jump to a guide:

| Guide | Covers |
| --- | --- |
| [Using bspm](docs/usage.md) | Build, run, clean, source discovery, modules, and editor setup |
| [Command reference](docs/cli.md) | Commands, accepted options, defaults, and directory selection |
| [Project configuration](docs/projects.md) | `bspm.build`, named targets, shared options, and dependencies |
| [Using packages](docs/packages.md) | `bspm.manifest`, version constraints, lockfiles, and package commands |
| [Registry authoring](docs/registries.md) | Package recipes, exported targets, and validation |

Built-in help is also available:

```console
bspm help
bspm help build
```

## Examples

The [example catalog](examples/README.md) lists build and run commands for
each example, including nested sources, module partitions, libraries,
configured projects, and registry packages.

Try a project with nested source and module folders from the repository root:

```console
bspm build examples/nested-sources
bspm run examples/nested-sources
```

## Development and tests

The implementation lives in [`bspm.cpp`](bspm.cpp). User-facing demonstrations
live in [`examples/`](examples/README.md); automated smoke coverage lives in
[`tests/smoke.py`](tests/smoke.py).

Run the full suite for an available toolchain.

```console
python tests/smoke.py
python tests/smoke.py --toolchain clang --level full
python tests/smoke.py --toolchain msvc --level full
```

The runner builds `bspm` in a temporary workspace. `--toolchain` accepts `gcc`,
`clang`, or `msvc`; `--level` accepts `core` or `full`. Defaults are `gcc` and
`full`. Core checks exercise publishing in a temporary registry. Full checks
also commit the fixture, validate it against local Git sources and run an
offline consumer. The [CI workflow](.github/workflows/smoke.yml) runs full
coverage on Windows. On Ubuntu, GCC and Clang run core checks plus the
[configured fmt consumer](examples/registry-package).

To include the same consumer check locally, add `--fmt-consumer`.

```console
python3 tests/smoke.py --toolchain gcc --level core --fmt-consumer
python3 tests/smoke.py --toolchain clang --level core --fmt-consumer
```

This option needs network access to fetch the pinned registry and fmt
sources. The harness copies the example to a temporary folder, installs
with `--locked`, builds offline and checks for `registry-package: 42` and
an unchanged lockfile. Set `CXX` to select the compiler for BSPM itself.
The example uses `g++` or `clang++` on `PATH`.

See the [changelog](CHANGELOG.md) for project history.

## License

`bspm` is available under the [MIT License](LICENSE).
