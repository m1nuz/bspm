# Registry authoring

[Documentation index](README.md) · [Using packages](packages.md)

## Table of contents

- [Registry layout](#registry-layout)
- [Package metadata and build recipes](#package-metadata-and-build-recipes)
- [Defaults and exported targets](#defaults-and-exported-targets)
- [Publish a version](#publish-a-version)
- [Validate packages and registries](#validate-packages-and-registries)

## Registry layout

**Breaking change for 0.3.0.** Use a CLI and registry from the same layout.
The development CLI requires the following filenames and provides no fallback
to the 0.2.0 layout. Existing project files keep their names. Regenerate
locks against the new registry after updating any exact recipe revisions.

A registry is a Git repository containing registry metadata, baseline package
versions, and versioned package recipes. A minimal layout is:

```text
my-registry/
├── bspm.registry
├── bspm.baseline
└── packages/
    └── answer/
        └── 1.0.0/
            ├── bspm.package
            └── bspm.recipe
```

Name the registry and declare its format in `bspm.registry`:

```text
registry my-registry
format 1
```

Select the version used by an unconstrained `require answer` in `bspm.baseline`:

```text
package answer 1.0.0#0
```

Commit the registry contents before consuming them from a project: lockfiles
pin a registry Git commit. See [registry selection](packages.md#choose-a-registry)
for configuring a consumer.

## Package metadata and build recipes

Each version has a `packages/<name>/<version>/bspm.package` file. For example:

```text
package answer
version 1.0.0
package-revision 0

source git <source-repository-url>
source-revision <full-git-commit>

build registry bspm.recipe

default-target answer
export-target answer
```

Replace `<source-repository-url>` and `<full-git-commit>` with the package's
Git repository and full source commit hash. The package name and version must
match their directory names. `package-revision` identifies the recipe revision
separately from the upstream source version.

`build registry bspm.recipe` loads a recipe beside `bspm.package`. To use a
recipe from the pinned source checkout instead, specify `build source bspm.build`.
Both recipes use the same [project configuration syntax](projects.md).
Registry-owned recipes must use the exact name `bspm.recipe`. An explicit
file list such as `--source src/format.cc src/os.cc` keeps unrelated
upstream tools and tests out of the library.

For a source repository containing `src/answer.cppm` and an `include/`
directory, a registry-owned `bspm.recipe` can contain:

```text
project answer
default answer

target answer . --lib -o answer \
    --source src/answer.cppm \
    --public-include include
```

The target path `.` refers to the package source checkout, even when the
recipe itself lives in the registry. `--public-include` makes the source's
`include/` directory available to consumers. A recipe can also export
[public build flags](projects.md#public-build-flags) with
`--public-compile-flag` and `--public-link-flag`.

For a [header-only package](projects.md#header-only-targets), export an
existing directory inside the pinned source tree. BSPM skips upstream
translation units, including any example programs.

```text
target json . --header-only --public-include include
```

Packages can declare transitive dependencies with `require` directives in
`bspm.package`, using the same [constraints](packages.md#declare-requirements-and-version-constraints)
as `bspm.manifest`. Their build targets choose which dependencies to consume with
`--depends @package` or `--depends package::target`.

For compatibility with older static library recipes, `dependency base ^1.0.0`
also adds `@base` to the package's default target. Use `require` and explicit
target references in new records. Declare a given dependency only once
across both spellings. The resolver checks that each selected registry
recipe is a file inside its package version directory. Source-owned recipes
are checked after source checkout.

## Defaults and exported targets

Recipe target names are local to the package. On import, they become namespaced:
the `answer` target above becomes `answer::answer`.

`default-target answer` selects the target used by the shorter `@answer`
dependency form. When metadata omits `default-target`, `bspm` uses the validated
default from the build recipe, including the automatic default of a
single-target recipe.

Repeated `export-target` directives restrict which recipe targets consumers
can reference. The effective default must also be exported when explicit
exports are present. Package-internal dependencies can still reference
private targets. A package with no `export-target` directives exports every
recipe target for compatibility.

For the package above, these are alternative consumer target definitions:

```text
target app app --bin -o demo --depends @answer
```

```text
target app app --bin -o demo --depends answer::answer
```

`bspm` validates defaults and exports when importing the package, then expands
`@answer` before planning the project.

## Publish a version

Start with an existing local registry containing `bspm.registry` and
`bspm.baseline`. The baseline can be empty. In your author directory,
create `bspm.manifest` with the package identity and any direct constraints.

```text
format 1
package math
version 2.0.0
require base ^1.0.0
```

Use `bspm.build` for local development and `bspm.recipe` to describe
the library targets to publish. This example assumes the registry
already provides a compatible `base` package with a default target.

```text
project math
target math . --lib -o math --source src/math.cpp --public-include include --depends @base
```

Use the full 40-digit hexadecimal ID of a commit in your local checkout.
Substitute your own HTTPS repository URL and commit in this preview.

```console
bspm publish --registry ../registry --source https://example.org/math.git --source-revision <commit> --baseline --dry-run
```

The preview prints the proposed metadata, recipe and requested default
pin. Review it, then repeat the command without `--dry-run` to write the
files. Omit `--baseline` to leave the current default unchanged.

- BSPM reads the author files from the current directory, a positional
  directory or `-C <dir>`. To package a separate upstream checkout, pass
  `--source-dir <mirrors>` with the repository at `<mirrors>/math`.
  Only the pinned Git tree supplies sources and includes. The HTTPS URL
  must omit credentials, query strings and fragments.
- The explicit registry controls resolution. Publishing leaves the author's
  lockfile untouched and preserves the manifest's `require` constraints.
- Write the desired `--depends` edges in `bspm.recipe`. The published recipe
  retains the exact target selections and comments in that file.
- Each target must be a library with sources or exported header-only
  include directories inside the pinned tree.
  A single target is the automatic default. Use `default <target>`
  with multiple targets. Publishing checks local inputs and resolves
  metadata without downloading dependencies or running a compiler.

The new directory `packages/math/2.0.0/` contains `bspm.package` and
`bspm.recipe` at package revision zero. Existing version directories
are protected, even if empty. BSPM reserves `.bspm.publish.tmp` in
the registry during a write. If a requested baseline replacement fails,
it tries to roll back the version. After an interruption inspect the
version, baseline and staging directory before retrying.

Review the Git changes and [validate the registry](#validate-packages-and-registries).
Test a consumer against the committed registry before sharing it. BSPM
leaves committing and pushing to the maintainer.

## Validate packages and registries

Validate a package version from the registry root, using either its directory
or metadata file:

```console
bspm package validate packages/answer/1.0.0
bspm package validate packages/answer/1.0.0/bspm.package
```

Package validation finds the containing registry and checks:

- Metadata names and versions match the package's directory location.
- The exact version and its complete dependency graph can be resolved.
- Every pinned source commit can be checked out into a temporary directory.
- Source-owned or registry-owned recipes, defaults, exports, and target references are valid.
- Package and target dependencies contain no cycles.

Validate every package version and the registry configuration for CI:

```console
bspm registry validate .
bspm registry validate path/to/my-registry
```

Registry validation additionally checks `bspm.registry`, every baseline
reference, every indexed package version, and each version's independently
resolvable dependency graph. It exits nonzero on the first error and prints
package and version counts on success.

Validation leaves the registry unchanged and removes its temporary source
cache afterward. Git and access to the pinned sources are required. These
commands validate recipes structurally; build a consumer project as well to
verify that package source code compiles and links.
