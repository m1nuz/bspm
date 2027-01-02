# Using bspm

[Documentation index](README.md) · [Command reference](cli.md)

## Table of contents

- [Build a folder](#build-a-folder)
- [Choose a compiler and build mode](#choose-a-compiler-and-build-mode)
- [Troubleshoot compiler errors](#troubleshoot-compiler-errors)
- [Build executables and libraries](#build-executables-and-libraries)
- [Discover sources](#discover-sources)
- [Use C++ modules](#use-c-modules)
- [Customize compilation](#customize-compilation)
- [Inspect builds and configure editors](#inspect-builds-and-configure-editors)
- [Run and clean](#run-and-clean)
- [Build outputs and incremental rebuilds](#build-outputs-and-incremental-rebuilds)

## Build a folder

A folder of C++ sources can be built directly, without a configuration file:

```console
bspm build examples/nested-sources
bspm run examples/nested-sources
```

To create a new folder project:

```console
bspm init hello
bspm build hello
bspm run hello
```

Inside a project folder, bare `build`, `run`, and `clean` use the current
directory. In a configured project, they select its default target instead. See
[project configuration](projects.md) for target selection and `--project`.

## Choose a compiler and build mode

The default build uses GCC, debug flags, and one compilation job. Select a
compiler explicitly or enable release mode:

```console
bspm build hello -c g++
bspm build hello -c clang++
bspm build hello -c msvc
bspm build hello --debug
bspm build hello --release
```

MSVC builds default to [`/utf-8`](https://learn.microsoft.com/en-us/cpp/build/reference/utf-8-set-source-and-executable-character-sets-to-utf-8)
for source and execution. BSPM omits this default when it sees `/utf-8`,
`/source-charset:` or `/execution-charset:` in private or public compiler
flags, including inherited flags, or in [`CL` or `_CL_`](https://learn.microsoft.com/en-us/cpp/build/reference/cl-environment-variables).
For a legacy source encoding, specify the charset explicitly. For example,
`--compile-flag /source-charset:.1252` selects Windows-1252 source text.

Release mode enables optimization and defines `NDEBUG`. Check that the
selected compiler and its associated tools are available:

```console
bspm doctor
bspm doctor -c clang++
bspm doctor -c msvc
```

For parallel compilation, supply a positive job count:

```console
bspm build hello -j 4
bspm build hello --jobs 4
```

Independent source files compile concurrently. Importable module units are
compiled in dependency levels, allowing independent interfaces in the same
level to compile in parallel.

## Troubleshoot compiler errors

Run the check for your compiler in the shell where the build failed.

```console
bspm doctor -c g++ -v
bspm doctor -c clang++ -v
bspm doctor -c msvc -v
```

Plain `doctor` checks for the compiler and archive tools. A missing
required tool gives `[fail]` and a nonzero exit code. Missing Git gives
a warning because only some package operations need it.

With `-v`, BSPM also runs the compiler to print its version and checks
for `std` and `std.compat`. GCC tests `-fmodules` and tries to preprocess
the sources. Clang and MSVC check the source paths. These module checks
are advisory. A project using ordinary headers can build even if a probe
prints a compiler error followed by a BSPM warning.

| Symptom | Next step |
| --- | --- |
| Missing `g++` or `clang++` | Install the C++ compiler and add its `bin` directory to `PATH`. |
| Missing `ar` | Install an archiver such as GNU binutils and put `ar` on `PATH` for static libraries. |
| Missing `cl.exe` or `lib.exe` | Install Visual Studio C++ build tools and open a Developer Command Prompt. |
| GCC rejects `-fmodules` | Use GCC 15 or newer for modules and header units. For a header unit such as `import <iostream>;`, you can use `#include <iostream>` instead. |
| GCC cannot preprocess `bits/std.cc` or `bits/std.compat.cc` | Check that the installed libstdc++ development files match your GCC version. |
| Clang cannot find `std` or `std.compat` | Set `BSPM_STD_MODULE` or `BSPM_STD_COMPAT_MODULE` to the absolute path of the corresponding module source. |
| MSVC cannot find `std` or `std.compat` | Check the Visual Studio C++ tools installation for `modules/std.ixx` and `modules/std.compat.ixx`. |

For a source error, read the first compiler message above the failed
step. Repeat the build with `-v` to see the command BSPM ran.

## Build executables and libraries

Use `-o` or `--output` to choose the output name. Executables are the default;
`--lib` and `--shared` select library targets:

```console
bspm build hello --bin -o hello
bspm build hello --output hello
bspm build examples/static-library --lib -o math
bspm build examples/shared-library --shared -o greeting
```

When the requested output name has no extension, `bspm` adds the appropriate
prefix and extension:

| Option | Windows | Unix-like systems |
| --- | --- | --- |
| `--bin -o hello` | `hello.exe` | `hello` |
| `--lib -o math` | `libmath.a` with GCC/Clang; `math.lib` with MSVC | `libmath.a` |
| `--shared -o greeting` | `greeting.dll` | `libgreeting.so` |

Outputs are placed under the target's profile-specific `build/` directory.
For projects that link an application to libraries, use
[target dependencies](projects.md#target-dependencies).

## Discover sources

`bspm` scans target directories recursively for `.c`, `.cpp`, `.cc`, `.cxx`,
`.c++`, `.cppm`, `.ixx`, and `.mpp` files. A target can use nested folders.

```text
hello/
├── src/
│   └── main.cpp
└── modules/
    └── hello.cppm
```

Generated directories such as `build/`, `.cache/`, and `gcm.cache/`, as well
as directories whose names start with `.`, are skipped during discovery.

BSPM 0.2.0 and later compile lowercase `.c` files as C17. Select
`-c g++` for GCC (`gcc` and `g++`), `-c clang++` for Clang (`clang` and
`clang++`), or `-c msvc` for `cl` with `/TC` on C files. Executables
still link with the C++ driver. Use `extern "C"` in C++ declarations of
C functions. See the [zlib example](packages.md#call-zlib-from-c).

Explicit compiler flags, including `--cxxflag` (an alias of
`--compile-flag`), apply to every source in a target. Keep flags
compatible with both languages or put the C files in a separate
library target. Use `--exclude` for previously ignored C sources
you want to keep out of the build.

Use `--source` to select files or directories, and `--exclude` to omit them.
Paths are relative to the target root. List one or more paths after each
option. A directory includes its subtree. Use explicit filenames when
only some files in a directory belong to the target.

```console
bspm build hello --source src modules --exclude src/generated src/tools
bspm build hello --source main.cpp "extra file.cpp" --include include generated
```

You can repeat a list option. Exclusions apply across all source lists.
A path that starts with a dash needs a directory prefix such as `./-test.cpp`.
BSPM treats paths literally and does no glob expansion.

## Use C++ modules

`bspm` discovers module declarations and imports, then orders compilation
according to their dependencies. Named modules can use primary interfaces,
implementation units, exported partitions, internal partitions, and local
partition imports.

For GCC, BSPM adds `-fmodules` when the target declares or imports a
module or uses a header unit. A target using ordinary `#include` directives
alone can build without that flag. The Ubuntu fmt consumer check covers
this ordinary C++ path. Module and header-unit support depend on the
compiler and standard library.

On Ubuntu with Clang 21 and libstdc++ 15, use the matching source
for the `std-module` example if `doctor` cannot locate it.

```sh
export BSPM_STD_MODULE=/usr/include/c++/15/bits/std.cc
bspm doctor -c clang++ -v
bspm build examples/std-module -c clang++
```

Adjust the path for your installed library. Ordinary named modules
and header units do not need this setting. See also
[importing modules across packages](packages.md#import-modules-across-packages).

The [module-partitions example](../examples/module-partitions) separates these
forms into individual files:

| File | Declaration or import |
| --- | --- |
| `math.cppm` | `export module math;` and `export import :ops;` |
| `ops.cppm` | `export module math:ops;` |
| `detail.cppm` | `module math:detail;` |
| `math.cpp` | `module math;` and `import :detail;` |
| `main.cpp` | `import math;` |

```console
bspm build examples/module-partitions
bspm run examples/module-partitions
```

The [header-unit](../examples/header-unit) and
[std-module](../examples/std-module) examples demonstrate `import <print>;`
and `import std;`. Their availability depends on compiler and standard-library
support. Both `bspm init` and `bspm init --project` generate a program
using `#include <iostream>`, so you can run the starter without configuring
modules or header units.

Clang stores precompiled header units under the profile's `.cache/`
directory. For example, `import <cstdio>;` uses `.cache/cstdio.pcm`.
Use `bspm build -v` to compare the precompiler's `-o` path with the
importer's `-fmodule-file` argument.

With Clang 20.1.8 and Windows SDK 10.0.26100.0, precompiling `<print>`
can fail on a non-inline definition in `wchar.h`. In a project created
by BSPM 0.1.0, replace `import <print>;` with `#include <print>` and
rebuild. Running `init` again leaves existing source files untouched.

## Customize compilation

Add include directories, preprocessor definitions, compiler flags, or linker
flags. Repeat an option for each value:

```console
bspm build hello --include include --define APP_DEBUG=1
bspm build hello --cxxflag -Wall --cxxflag -Wextra
bspm build hello --include "third party/include"
```

For example, with GCC or Clang on a platform using `-pthread`:

```console
bspm build hello --cxxflag -pthread --ldflag -pthread
```

Include paths are relative to the target root. `--public-include <dir>` also
exports an include directory to dependent targets; see
[public include directories](projects.md#public-include-directories).

## Inspect builds and configure editors

Print compile and link commands without running them:

```console
bspm build hello --dry-run
```

Print commands as the build runs, or show the discovered graph before building:

```console
bspm build hello -v
bspm build hello --explain
```

Inspect target dependencies, source units, module declarations, and imports
without compiling:

```console
bspm graph examples/nested-sources
bspm graph examples/project-config --project
```

Generate `compile_commands.json` for editor tooling:

```console
bspm compile-commands examples/nested-sources
bspm compile-commands examples/project-config --project
```

For a folder target, the database is written to that folder. For a configured
project, it is written to the project root and includes the selected targets
and their dependencies. Run `bspm compile-commands all` from the project root
to include every configured target. Regenerate it after changing sources,
target selection, or build options.

`graph`, `compile-commands`, and `build --dry-run` still plan package
dependencies when `bspm.manifest` is present. They can fetch sources, populate
caches, and create a lockfile even though no compilation occurs.

## Run and clean

Build first, then run the produced executable:

```console
bspm build hello
bspm run hello
bspm run hello -v
```

`run` launches an existing executable without rebuilding it. Libraries
are not runnable.

In a configured project, `bspm run app` looks for the output declared by
`app` in `bspm.build`. Bare `bspm run` uses the default target. BSPM checks
the configured profile first, then looks for the same output path in other
compiler and mode profiles. If several match, it uses the most recently
modified one. If the output is missing, the command exits with an error
and suggests the build command for that target.

For a plain folder, BSPM looks for the default executable first. If it
is missing, BSPM uses the newest executable under `build/` so that
`bspm build hello -o demo` followed by `bspm run hello` works. Launch an
executable directly to select a specific profile or pass program arguments.

Remove generated build outputs:

```console
bspm clean hello
```

`clean` removes all compiler and mode profiles for the selected target.
For a plain folder it removes the entire `build/` directory. Package
caches under `.bspm/` are retained.

## Build outputs and incremental rebuilds

Plain folders and targets with a source directory of their own use this layout.

```text
hello/build/
├── gcc-debug/
├── gcc-release/
├── clang-debug/
└── msvc-debug/
```

[Targets sharing a source folder](projects.md#share-a-source-folder) each
get a subdirectory under `build/`, such as `build/target-first/gcc-debug/`.

Object files keep the source extension. For example, GCC and Clang compile
`src/part.cc` and `src/part.cpp` to `src/part.cc.o` and `src/part.cpp.o`
inside the profile. MSVC uses `.obj`. The next build creates the new files
automatically. If a script reads `main.o` directly, update it to read
`main.cpp.o` or regenerate `compile_commands.json` with `bspm compile-commands`
and use its `output` field.

Each profile keeps a `.bspm-state` file. GCC and Clang write Make
dependency files and MSVC writes JSON with `/sourceDependencies`.
Each source has its own `.d` report, including during parallel builds.
Changing a header rebuilds the sources that include it. Changing only
a linker flag reruns the affected links. Removing a source from a
static library removes its object from the next archive.

Generated headers also count as inputs when they live in the active
build directory. For example, if a generator writes
`build/gcc-debug/generated/config.hpp`, run
`bspm build --include build/gcc-debug/generated` after generation.
Regenerate the header after `bspm clean` removes the build directory.

Run `bspm build -v` twice to check which steps BSPM reuses. Switching
between `-j 1` and `-j 4` preserves reusable results. A dry run prints
all commands and leaves the state file unchanged. An older state file
or a failed build causes the next build to regenerate that profile.
Run `bspm clean` after replacing a toolchain or restoring files with
unchanged sizes and timestamps.

GCC header units are cached under the profile's `gcm.cache/` directory. They
are reused while the compiler command remains unchanged. Changing compiler
flags or removing a generated `.gcm` artifact rebuilds the header unit and
its importer.
