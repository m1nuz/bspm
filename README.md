# bspm

[![build](https://github.com/m1nuz/bspm/actions/workflows/smoke.yml/badge.svg?event=push)](https://github.com/m1nuz/bspm/actions/workflows/smoke.yml)

An experimental, single-file tool for building C++ projects with modules.

Install a [release binary](#install-a-release-binary) or build BSPM from
[`bspm.cpp`](bspm.cpp) with a C++23 compiler. Build a folder directly, add an optional
`bspm.build` file for multiple targets, or consume registry packages with
[`bspm.manifest`](docs/packages.md).

**Using packages?** [Build BSPM from source](#build-from-source) for the current
[registry layout](docs/registries.md#registry-layout) and [grouped build options](docs/cli.md#build-options).
The 0.2.0 binaries require the [previous registry layout](docs/packages.md#add-a-package-to-a-folder-project)
and [0.2.0 examples](https://github.com/m1nuz/bspm/tree/0.2.0/examples).

## Table of contents

- [Features](#features)
- [Install a release binary](#install-a-release-binary)
- [Build from source](#build-from-source)
- [Quick start](#quick-start)
- [Documentation](#documentation)
- [Examples](#examples)
- [Development and tests](#development-and-tests)
- [Report a bug](#report-a-bug)
- [License](#license)

## Features

- Recursive source discovery, C++ modules and partitions, and header units.
- [C17 and C++ sources](docs/usage.md#discover-sources) in the same target.
- Executable, static library, and shared library targets with GCC, Clang, or MSVC.
- [Header-only targets](docs/projects.md#header-only-targets) for local libraries and packages.
- [Platform-specific definitions and system libraries](docs/projects.md#platform-specific-linking) for Windows and Linux.
- Debug and release profiles, incremental rebuilds, and parallel compilation.
- Optional multi-target projects with module, library, and public include dependencies.
- [Run test executables](docs/projects.md#run-tests) with `bspm test`.
- Source packages from Git registries, version constraints, and reproducible lockfiles.
- [Offline installation and package prebuilds](docs/packages.md#install-offline) for folder and configured projects.
- [Local publishing](docs/registries.md#publish-a-version) with a preview and optional baseline updates.
- Build graph inspection, compiler diagnostics, and compilation databases for editors.

## Install a release binary

On the [releases page](https://github.com/m1nuz/bspm/releases), open
**Assets** for the version you want. Download both files for your platform
into the same directory and run the commands below from there.

| Platform | Archive | SHA-256 checksum |
| --- | --- | --- |
| Windows x86-64 | `bspm-0.2.0-windows-x86_64.zip` | `bspm-0.2.0-windows-x86_64.zip.sha256` |
| Linux x86-64 | `bspm-0.2.0-linux-x86_64.tar.gz` | `bspm-0.2.0-linux-x86_64.tar.gz.sha256` |

These commands use `0.2.0`. For another release, substitute its tag.
Version 0.1.0 ships as source only.

Each archive contains BSPM and its license. Install a C++ compiler and
build tools for your projects, a C compiler for C sources and Git to
fetch registry packages.
For other platforms, [build from source](#build-from-source).

### Windows x86-64

The Windows executable links the MSVC runtime statically. Run the following in
Developer PowerShell for Visual Studio 2022 with the C++ tools installed.

```powershell
$version = '0.2.0'
$archive = "bspm-$version-windows-x86_64.zip"
$expected = ((Get-Content "$archive.sha256" -Raw -ErrorAction Stop) -split '\s+')[0]
if ((Get-FileHash $archive -Algorithm SHA256 -ErrorAction Stop).Hash -ne $expected) {
    throw 'BSPM checksum mismatch'
}
$bin = Join-Path $HOME "bspm\$version"
Expand-Archive -LiteralPath $archive -DestinationPath $bin -ErrorAction Stop
$env:PATH = "$bin;$env:PATH"
bspm version
bspm doctor -c msvc
```

### Linux x86-64

The tarball targets Ubuntu 24.04 with glibc. The executable links
libgcc and libstdc++ statically. The starter was tested with
GCC 14 available as `g++` on `PATH`. For projects using named modules
or header units, use GCC 15 or newer or a compatible Clang toolchain.

```sh
version=0.2.0
archive="bspm-$version-linux-x86_64.tar.gz"
bin="$HOME/.local/opt/bspm/$version"
sha256sum --check "$archive.sha256" &&
  mkdir -p "$bin" &&
  tar -xzf "$archive" -C "$bin" &&
  export PATH="$bin:$PATH" &&
  bspm version &&
  bspm doctor -c g++
```

Both examples add the installation directory to `PATH` for the current
shell. To keep it available, add that directory to your user `PATH`.
Continue with the [quick start](#quick-start). For MSVC, use
`bspm doctor -c msvc` and `bspm build hello -c msvc`.

## Build from source

Use a C++23 compiler and standard library with support for `<print>` and
`<format>`. Module and standard-library import support also depends on the
toolchain used to build your projects. Git is needed when fetching registry
packages. The test and packaging scripts also use Python 3.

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

The generated program prints `Hello, world!` using `#include <iostream>`.
Both starter layouts build without header units. Builds default to GCC
and debug mode. Select another compiler with `bspm build hello -c clang++`
or `bspm build hello -c msvc`.

Running `init` again preserves your source. For projects created by 0.1.0
that import `<print>`, see the [Windows Clang workaround](docs/usage.md#use-c-modules).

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

The [test report application](examples/test-report/README.md) combines
a C++ module, JSON parsing, formatting and logging. Restore its pinned
packages once, then build and test it offline.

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
`full`. Core checks build and run both `init` layouts with the selected
compiler and exercise publishing in a temporary registry. Full checks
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

Add `--test-report` to exercise the [standalone application](examples/test-report/README.md).
The smoke workflow enables it on Windows with GCC and MSVC and on
Ubuntu with Clang. GCC needs version 15 or newer for this example.

```console
python tests/smoke.py --toolchain gcc --level full --test-report
python3 tests/smoke.py --toolchain clang --level core --fmt-consumer --test-report
python tests/smoke.py --toolchain msvc --level full --test-report
```

The check copies the project without caches, restores its lock over the
network once and disables Git transfers for the remaining commands.
It checks the sample output, both test executables and a second build
that should reuse every output. It also changes the module's threshold
in the temporary copy, verifies both tests fail and restores the module
to verify both pass. The lock must stay unchanged throughout.

The [binary workflow](.github/workflows/binaries.yml) builds both archives
and tests the downloads on fresh runners. Branch and manual runs produce
temporary artifacts. Publishing a GitHub release triggers the upload of
the verified archives and checksums to that release.

See the [changelog](CHANGELOG.md) for project history.

## Report a bug

For build failures, run [`bspm doctor -v`](docs/usage.md#troubleshoot-compiler-errors)
with the same `-c` option and in the same shell as the failing build.
Include the first compiler error, `bspm version`, your OS and the smallest
project and commands that reproduce the problem in a
[bug report](https://github.com/m1nuz/bspm/issues/new?template=bug_report.yml).
Remove credentials, private URLs and personal paths before posting.

## License

`bspm` is available under the [MIT License](LICENSE).
