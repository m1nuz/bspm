from __future__ import annotations

import argparse
import json
import os
import shlex
import shutil
import stat
import subprocess
import sys
import tempfile
from dataclasses import dataclass
from pathlib import Path
from typing import Iterable, Literal


ROOT = Path(__file__).resolve().parents[1]
FIXTURES = ROOT / "tests" / "smoke"
Level = Literal["core", "full"]


@dataclass(frozen=True)
class Toolchain:
    name: str
    bspm_selector: str
    profile: str
    executable_suffix: str
    static_library_name: str
    shared_library_name: str
    app_name: str
    build_driver: str

    @property
    def object_suffix(self) -> str:
        return ".obj" if self.name == "msvc" else ".o"


def host_executable_suffix() -> str:
    return ".exe" if os.name == "nt" else ""


def shared_library_name_for(prefix: str) -> str:
    if os.name == "nt":
        return f"{prefix}.dll"
    if sys.platform == "darwin":
        return f"lib{prefix}.dylib"
    return f"lib{prefix}.so"


def static_library_name_for(toolchain: str, prefix: str) -> str:
    if toolchain == "msvc":
        return f"{prefix}.lib"
    return f"lib{prefix}.a"


def create_toolchain(name: str) -> Toolchain:
    executable_suffix = host_executable_suffix()
    if name == "gcc":
        return Toolchain(
            name="gcc",
            bspm_selector="g++",
            profile="gcc-debug",
            executable_suffix=executable_suffix,
            static_library_name=static_library_name_for("gcc", "math"),
            shared_library_name=shared_library_name_for("greeting"),
            app_name=f"demo{executable_suffix}",
            build_driver=os.environ.get("CXX", "g++"),
        )
    if name == "clang":
        return Toolchain(
            name="clang",
            bspm_selector="clang++",
            profile="clang-debug",
            executable_suffix=executable_suffix,
            static_library_name=static_library_name_for("clang", "math"),
            shared_library_name=shared_library_name_for("greeting"),
            app_name=f"demo{executable_suffix}",
            build_driver=os.environ.get("CXX", "clang++"),
        )
    if name == "msvc":
        return Toolchain(
            name="msvc",
            bspm_selector="msvc",
            profile="msvc-debug",
            executable_suffix=".exe",
            static_library_name=static_library_name_for("msvc", "math"),
            shared_library_name="greeting.dll",
            app_name="demo.exe",
            build_driver="cl",
        )
    raise ValueError(f"unsupported toolchain: {name}")


def format_command(command: Iterable[object]) -> str:
    return " ".join(shlex.quote(str(part)) for part in command)


def run(
    command: list[object],
    *,
    cwd: Path | None = None,
    expected: int = 0,
    env: dict[str, str] | None = None,
) -> subprocess.CompletedProcess[str]:
    printable = format_command(command)
    location = cwd or ROOT
    print(f"+ ({location}) {printable}")

    result = subprocess.run(
        [str(part) for part in command],
        cwd=location,
        text=True,
        capture_output=True,
        env=env,
    )

    if result.returncode != expected:
        raise AssertionError(
            f"expected exit code {expected}, got {result.returncode}\n"
            f"command: {printable}\n"
            f"stdout:\n{result.stdout}\n"
            f"stderr:\n{result.stderr}"
        )

    return result


def expect(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


def copy_fixture(name: str, workspace: Path, *, suffix: str = "") -> Path:
    source = FIXTURES / name
    destination = workspace / f"{name}{suffix}"
    shutil.copytree(source, destination)
    return destination


def create_registry_package_fixture(
    workspace: Path,
    *,
    suffix: str = "",
    declare_package_default: bool = True,
) -> Path:
    source = workspace / f"answer-package-source{suffix}"
    (source / "include").mkdir(parents=True)
    (source / "src").mkdir()
    (source / "include" / "answer.hpp").write_text("constexpr int answer_offset() { return 0; }\n")
    (source / "src" / "answer.cppm").write_text("export module answer;\n\nexport int answer() { return 42; }\n")

    run(["git", "init"], cwd=source)
    run(["git", "config", "user.name", "bspm smoke"], cwd=source)
    run(["git", "config", "user.email", "bspm-smoke@example.invalid"], cwd=source)
    run(["git", "add", "."], cwd=source)
    run(["git", "commit", "-m", "Create answer package"], cwd=source)
    revision = run(["git", "rev-parse", "HEAD"], cwd=source).stdout.strip()

    registry = workspace / f"test-registry{suffix}"
    package = registry / "packages" / "answer" / "1.0.0"
    package.mkdir(parents=True)
    (registry / "bspm.registry").write_text("registry smoke\nformat 1\n")
    (registry / "bspm.baseline").write_text("package answer 1.0.0#0\n")
    package_metadata = (
        "package answer\n"
        "version 1.0.0\n"
        "package-revision 0\n\n"
        f'source git "{source.as_posix()}"\n'
        f"source-revision {revision}\n\n"
        "build registry bspm.recipe\n\n"
    )
    if declare_package_default:
        package_metadata += "default-target answer\n"
    package_metadata += "export-target answer\n"
    (package / "bspm.package").write_text(package_metadata)
    (package / "bspm.recipe").write_text(
        "project answer\n"
        "default answer\n\n"
        "target answer . --lib -o answer \\\n"
        "    --source src/answer.cppm \\\n"
        "    --public-include include\n"
        "target private . --lib -o answer-private --source src/answer.cppm\n"
    )

    run(["git", "init"], cwd=registry)
    run(["git", "config", "user.name", "bspm smoke"], cwd=registry)
    run(["git", "config", "user.email", "bspm-smoke@example.invalid"], cwd=registry)
    run(["git", "add", "."], cwd=registry)
    run(["git", "commit", "-m", "Create test registry"], cwd=registry)

    consumer = copy_fixture("package-consumer", workspace, suffix=suffix)
    (consumer / "bspm.manifest").write_text(f'format 1\npackage project\nversion 0.1.0\nregistry "{registry.as_uri()}"\nrequire answer\n')
    return consumer


def create_implicit_registry_package_fixture(workspace: Path, *, suffix: str = "") -> Path:
    consumer = create_registry_package_fixture(workspace, suffix=suffix, declare_package_default=False)
    (consumer / "bspm.build").unlink()
    shutil.move(consumer / "app" / "main.cpp", consumer / "main.cpp")
    (consumer / "app").rmdir()

    manifest = consumer / "bspm.manifest"
    manifest.write_text(manifest.read_text().replace("require answer\n", ""))
    return consumer


def write_semver_registry_package(
    registry: Path,
    source: Path,
    source_revision: str,
    name: str,
    version: str,
    requirements: list[tuple[str, str]],
) -> None:
    package = registry / "packages" / name / version
    package.mkdir(parents=True)
    requirement_lines = "".join(f"require {dependency} {constraint}\n" for dependency, constraint in requirements)
    (package / "bspm.package").write_text(
        f"package {name}\n"
        f"version {version}\n"
        "package-revision 0\n\n"
        f'source git "{source.as_posix()}"\n'
        f"source-revision {source_revision}\n\n"
        "build registry bspm.recipe\n\n"
        "default-target core\n"
        "export-target core\n"
        f"{requirement_lines}"
    )
    (package / "bspm.recipe").write_text(
        f"project {name}\n"
        "default core\n\n"
        f"target core . --lib -o {name} --source src/package.cpp --public-include include\n"
    )


def create_semver_registry_fixture(workspace: Path) -> tuple[Path, Path, Path, str]:
    source = workspace / "semver-package-source"
    (source / "src").mkdir(parents=True)
    (source / "include").mkdir()
    (source / "src" / "package.cpp").write_text("int semver_package_value() { return 1; }\n")
    (source / "include" / "package.hpp").write_text("int semver_package_value();\n")
    run(["git", "init"], cwd=source)
    run(["git", "config", "user.name", "bspm smoke"], cwd=source)
    run(["git", "config", "user.email", "bspm-smoke@example.invalid"], cwd=source)
    run(["git", "add", "."], cwd=source)
    run(["git", "commit", "-m", "Create semantic-version package source"], cwd=source)
    source_revision = run(["git", "rev-parse", "HEAD"], cwd=source).stdout.strip()

    registry = workspace / "semver-registry"
    registry.mkdir()
    (registry / "bspm.registry").write_text("registry semver-smoke\nformat 1\n")
    (registry / "bspm.baseline").write_text(
        "package addon 2.0.0#0\n"
        "package chooser 2.0.0#0\n"
        "package leaf 1.5.0#0\n"
        "package narrow 1.0.0#0\n"
        "package right 1.0.0#0\n"
    )

    for version in ("1.0.0", "1.5.0", "1.9.0", "2.0.0"):
        write_semver_registry_package(registry, source, source_revision, "leaf", version, [])
    write_semver_registry_package(registry, source, source_revision, "chooser", "1.0.0", [("leaf", "^1.0.0")])
    write_semver_registry_package(registry, source, source_revision, "chooser", "2.0.0", [("leaf", "^2.0.0")])
    write_semver_registry_package(registry, source, source_revision, "right", "1.0.0", [("leaf", "^1.5.0")])
    write_semver_registry_package(registry, source, source_revision, "narrow", "1.0.0", [("leaf", "~1.5.0")])
    write_semver_registry_package(registry, source, source_revision, "narrow", "2.0.0", [("leaf", "^2.0.0")])
    for version in ("1.0.0", "1.2.0", "2.0.0"):
        write_semver_registry_package(registry, source, source_revision, "addon", version, [])

    run(["git", "init"], cwd=registry)
    run(["git", "config", "user.name", "bspm smoke"], cwd=registry)
    run(["git", "config", "user.email", "bspm-smoke@example.invalid"], cwd=registry)
    run(["git", "add", "."], cwd=registry)
    run(["git", "commit", "-m", "Create semantic-version registry"], cwd=registry)

    consumer = workspace / "semver-consumer"
    consumer.mkdir()
    (consumer / "main.cpp").write_text("int main() { return 0; }\n")
    (consumer / "bspm.manifest").write_text(
        f'format 1\npackage project\nversion 0.1.0\nregistry "{registry.as_uri()}"\n'
        "require chooser >=1.0.0 <3.0.0\n"
        "require right ^1.0.0\n"
        "require narrow ^1.0.0\n"
    )
    return consumer, registry, source, source_revision


def build_bspm(workspace: Path, toolchain: Toolchain) -> Path:
    executable = workspace / f"bspm{toolchain.executable_suffix}"

    if toolchain.name == "gcc":
        run(
            [
                toolchain.build_driver,
                "-std=c++23",
                "-Wpedantic",
                "-Wall",
                "-Wextra",
                "-Werror",
                ROOT / "bspm.cpp",
                "-O2",
                "-lstdc++exp",
                "-o",
                executable,
            ]
        )
    elif toolchain.name == "clang":
        run(
            [
                toolchain.build_driver,
                "-std=c++23",
                "-Wpedantic",
                "-Wall",
                "-Wextra",
                "-Werror",
                ROOT / "bspm.cpp",
                "-O2",
                "-o",
                executable,
            ]
        )
    else:
        run(["cl", "/std:c++latest", "/EHsc", "/nologo", ROOT / "bspm.cpp", f"/Fe{executable}"])

    return executable


def build_command(bspm: Path, toolchain: Toolchain, *args: object) -> list[object]:
    return [bspm, "build", *args, "-c", toolchain.bspm_selector]


def assert_generated_project_scaffolds(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    simple = workspace / "generated-simple"
    for name in ("generated-simple", "folder with spaces"):
        folder = workspace / name
        run([bspm, "init", folder])
        expected = f"format 1\npackage {name.replace(' ', '-')}\nversion 0.1.0\n"
        expect((folder / "bspm.manifest").read_text() == expected, "init should write a valid package identity")
        expect(not (folder / "bspm.deps").exists(), "init must create only the manifest")
        run(build_command(bspm, toolchain, folder))
        output = run([bspm, "run", folder]).stdout
        expect(output.splitlines() == ["Hello, world!"], f"unexpected folder starter output: {output!r}")
    expect(not (simple / "bspm.lock").exists(), "plain init should not create an unresolved lockfile")
    expect(".bspm/" in (simple / ".gitignore").read_text(), "plain init should ignore package caches")
    expect((simple / "main.cpp").is_file(), "plain init should create main.cpp")

    project = workspace / "generated-project"
    run([bspm, "init", project, "--project"])
    run(build_command(bspm, toolchain), cwd=project)
    output = run([bspm, "run"], cwd=project).stdout
    expect(output.splitlines() == ["Hello, world!"], f"unexpected configured starter output: {output!r}")
    manifest = project / "bspm.manifest"
    expect(manifest.read_text() == "format 1\npackage generated-project\nversion 0.1.0\n", "project identity")
    manifest.write_text(manifest.read_text() + "# keep user edits\n")
    for folder, args, source in ((simple, [], simple / "main.cpp"),
                                 (project, ["--project"], project / "app/main.cpp")):
        edited = source.read_bytes() + b"// keep user edits\n"
        source.write_bytes(edited)
        run([bspm, "init", *args], cwd=folder)
        expect(source.read_bytes() == edited, "reinitialization should preserve the source")
    expect("# keep user edits" in manifest.read_text(), "reinitialization should preserve the manifest")
    expect(not (project / "bspm.deps").exists(), "project init uses one manifest")
    empty = workspace / "empty folder"
    empty.mkdir()
    run([bspm, "add", "empty-folder"], cwd=empty, expected=1)
    expect(not list(empty.iterdir()), "reject self-dependency before creating a manifest")
    run([bspm, "init", "."], cwd=empty)
    expect("package empty-folder\n" in (empty / "bspm.manifest").read_text(), "use the current folder name")
    expect(not (project / "bspm.lock").exists(), "project init should not create an unresolved lockfile")
    expect(".bspm/" in (project / ".gitignore").read_text(), "project init should ignore package caches")
    expect((project / "bspm.build").is_file(), "project init should create bspm.build")
    expect((project / "app" / "main.cpp").is_file(), "project init should create app/main.cpp")


def assert_package_input_protection(bspm: Path, workspace: Path) -> None:
    project = workspace / "old-inputs"
    project.mkdir()
    (project / "main.cpp").write_text("int main() {}\n")
    manifest = project / "bspm.manifest"
    header = "format 1\npackage hello\nversion 0.1.0\n"
    manifest.write_text(header + "dependency fmt\n")
    deps = project / "bspm.deps"
    lock = project / "bspm.lock"
    example = ROOT / "examples" / "simple" / "bspm.lock"
    git_lock = example.read_bytes().replace(b"project simple ", b"project hello ")
    lock.write_bytes(git_lock)
    env = {**os.environ, "GIT_ALLOW_PROTOCOL": "file", "GIT_TERMINAL_PROMPT": "0"}

    def snapshot() -> dict[Path, tuple[bytes, int] | None]:
        return {p: (p.read_bytes(), p.stat().st_mtime_ns) if p.is_file() else None for p in project.rglob("*")}

    def reject(args: list[object], *messages: str) -> None:
        before = snapshot()
        result = run([bspm, *args], expected=1, env=env)
        expect(snapshot() == before, f"{args} changed an incompatible project")
        for message in messages:
            expect(message in result.stdout, f"missing {message} in {result.stdout}")

    update = ["update", "-C", project]
    reject(update, "bspm.manifest")
    for args in (["install"], ["update", "fmt"], ["add", "other"], ["remove", "fmt"],
                 ["search"], ["info", "fmt"], ["outdated"]):
        reject([*args, "-C", project], "bspm.manifest")
    reject(["init", project, "--project"], "bspm.manifest")
    lock.unlink()
    for command in ("build", "graph", "compile-commands"):
        reject([command, project], "bspm.manifest")
    reject(["build", project, "--dry-run"], "bspm.manifest")
    manifest.unlink()
    deps.write_bytes(b"# preserve comments\r\nrequire fmt\r\n")
    lock.write_bytes(git_lock)
    for args in (["install"], ["update"], ["add", "other"], ["remove", "fmt"], ["search"], ["info", "fmt"],
                 ["outdated"], ["resolve"], ["lock"]):
        reject([*args, "-C", project], "bspm.deps", "bspm.manifest")
    reject(["init", project], "bspm.deps")
    reject(["build", project, "--dry-run"], "bspm.deps")
    config = project / "bspm.build"
    config.write_text("project demo\ntarget app . --bin\n")
    manifest.write_text(header + "require fmt\n")
    for command in ("build", "graph", "compile-commands"):
        reject([command, project, "--project"], "bspm.manifest", "bspm.deps")
    reject(update, "bspm.manifest", "bspm.deps")
    config.unlink()
    deps.unlink()
    for contents in (b"format 99\n", b"not a lock\n", b"", git_lock + b"\nproject hello 0.1.0\n"):
        lock.write_bytes(contents)
        reject(update, "bspm.lock")
        reject(["add", "other", "-C", project], "bspm.lock")
        reject(["remove", "fmt", "-C", project], "bspm.lock")
    lock.write_bytes(git_lock)
    manifest.write_text(header + "registry ../different\nrequire fmt\n")
    for args in (["add", "other"], ["remove", "fmt"], ["update", "fmt"], ["install"]):
        reject([*args, "-C", project], "bspm.manifest", "bspm.lock", "registry")
    manifest.unlink()
    reject(update, "bspm.manifest")
    reject(["build", project, "--dry-run"], "bspm.manifest")
    reject(["init", project], "bspm.manifest")
    manifest.mkdir()
    reject(update, "bspm.manifest")
    manifest.rmdir()
    lock.unlink()
    manifest.write_text(header)
    legacy = project / ".dependencies"
    legacy.write_bytes(b"require legacy\n")
    reject(update, ".dependencies")
    legacy.write_bytes(b"")
    run([bspm, *update], env=env)
    expect(not lock.exists() and legacy.exists(), "empty legacy placeholder beside bspm.manifest is harmless")


def assert_cli_basics(bspm: Path, toolchain: Toolchain) -> None:
    help_result = run([bspm, "help"])
    expect("Usage:" in help_result.stdout, "help output should include Usage")
    expect("bspm.manifest" in run([bspm, "help", "init"]).stdout, "document the generated manifest")

    doctor_result = run([bspm, "doctor", "-c", toolchain.bspm_selector])
    expect("bspm doctor" in doctor_result.stdout, "doctor output should include command title")
    expect("profile:" in doctor_result.stdout, "doctor output should include selected profile")
    module_flag = {"gcc": "-fmodules", "clang": "-fmodule-file", "msvc": "/reference"}[toolchain.name]
    expect(module_flag in doctor_result.stdout, "doctor should describe the active compiler's module flags")
    if toolchain.name == "msvc" and os.environ.get("VSCMD_VER"):
        expect("[ok] Visual Studio developer environment: already active" in doctor_result.stdout,
               "doctor should recognize the active Visual Studio developer shell")

    graph_help_result = run([bspm, "help", "graph"])
    expect("discovered project targets" in graph_help_result.stdout, "graph help should describe graph output")

    compile_commands_help_result = run([bspm, "help", "compile-commands"])
    expect("compile_commands.json" in compile_commands_help_result.stdout, "compile-commands help should describe output")

    publish_help = run([bspm, "help", "publish"]).stdout
    for option in ("--registry", "--source", "--source-revision", "--source-dir", "--baseline", "--dry-run"):
        expect(option in publish_help, f"publish help should describe {option}")
    install_help_result = run([bspm, "help", "install"])
    expect("bspm.manifest" in run([bspm, "help", "resolve"]).stdout, "describe read-only manifest resolution")
    expect("--migrate" in run([bspm, "help", "lock"]).stdout, "describe explicit lock migration")
    expect("bspm.lock" in install_help_result.stdout, "install help should describe locked installation")
    for option in ("--source-dir", "--registry", "--offline", "--prebuild"):
        expect(option in install_help_result.stdout, f"install help should describe {option}")

    search_help_result = run([bspm, "help", "search"])
    expect("selected registry" in search_help_result.stdout, "search help should describe registry discovery")

    info_help_result = run([bspm, "help", "info"])
    expect("all registry versions" in info_help_result.stdout, "info help should describe package metadata")

    outdated_help_result = run([bspm, "help", "outdated"])
    expect("newest compatible solution" in outdated_help_result.stdout, "outdated help should describe comparison")

    package_help_result = run([bspm, "help", "package"])
    expect("package validate" in package_help_result.stdout, "package help should describe package validation")

    registry_help_result = run([bspm, "help", "registry"])
    expect("registry validate" in registry_help_result.stdout, "registry help should describe registry validation")

    update_help_result = run([bspm, "help", "update"])
    expect("[package]" in update_help_result.stdout, "update help should describe selective updates")

    add_help_result = run([bspm, "help", "add"])
    expect("<package> [constraint]" in add_help_result.stdout, "add help should describe package constraints")

    remove_help_result = run([bspm, "help", "remove"])
    expect("prune" in remove_help_result.stdout, "remove help should describe lockfile pruning")

    changelog = (ROOT / "CHANGELOG.md").read_text(encoding="utf-8")
    release = next(line for line in changelog.splitlines() if line.startswith("## ["))
    version = release.split("[", 1)[1].split("]", 1)[0]
    expected = f"bspm {version}"
    expect(run([bspm, "version"]).stdout.splitlines() == [expected], f"version must match {release}")
    expect(help_result.stdout.splitlines()[0] == expected, f"help must start with {expected}")

    unknown_result = run([bspm, "unknown-command"], expected=1)
    expect("unknown command" in unknown_result.stdout, "unknown command should be reported")


def assert_compiler_diagnostics(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    doctor = [bspm, "doctor", "-c", toolchain.bspm_selector, "-v"]
    env = os.environ.copy()
    if toolchain.name == "clang":
        env["BSPM_STD_MODULE"] = str(workspace / "missing std.ixx")
        env["BSPM_STD_COMPAT_MODULE"] = str(workspace / "missing compat.ixx")
    details = run(doctor, env=env).stdout
    expect("compiler version" in details, "verbose doctor should report the selected driver")
    if toolchain.name == "msvc":
        expect("] std:" in details and "] std.compat:" in details, "check both Visual Studio module sources")
        return

    plain = copy_fixture("simple-bin", workspace, suffix="-doctor")
    run(build_command(bspm, toolchain, plain), env=env)
    expect(run([bspm, "run", plain], env=env).stdout.strip() == "simple-bin: ok",
           "optional module checks must not block ordinary builds")
    (plain / "main.cpp").write_text("#error diagnostic_fixture\n")
    broken = run(build_command(bspm, toolchain, plain), env=env, expected=1)
    expect("diagnostic_fixture" in broken.stderr and "main.cpp" in broken.stdout
           and "was not found on PATH" not in broken.stdout and "-fmodules" not in broken.stdout,
           "keep the compiler's source error distinct from tool and module failures")
    if toolchain.name == "clang":
        expect("[warn] std:" in details and "BSPM_STD_COMPAT_MODULE" in details, "warn about invalid overrides")
        module = workspace / "missing-standard-module"
        module.mkdir()
        (module / "main.cpp").write_text("import std;\nint main() {}\n")
        error = run(build_command(bspm, toolchain, module), env=env, expected=1).stdout
        expect("BSPM_STD_MODULE" in error and "missing std.ixx" in error, "identify the missing source and setting")
    else:
        probe = subprocess.run(["g++", "-std=c++23", "-fmodules", "-fsyntax-only", "-x", "c++", os.devnull],
                               capture_output=True)
        if probe.returncode:
            expect("[warn] GCC modules" in details, "a failed module probe should be advisory")
            header = copy_fixture("header-unit", workspace, suffix="-doctor")
            error = run(build_command(bspm, toolchain, header), expected=1).stdout
            expect("-fmodules" in error and "doctor -c g++ -v" in error, "explain GCC's module flag requirement")
        else:
            expect("[ok] GCC modules" in details and "] std.compat:" in details, "check GCC standard modules")

    # Keep the MinGW runtime available to BSPM itself while hiding the build tools.
    isolated = workspace / "no-tools"
    isolated.mkdir()
    if os.name == "nt":
        for dll in ("libgcc_s_seh-1.dll", "libstdc++-6.dll", "libwinpthread-1.dll"):
            for directory in os.get_exec_path():
                path = Path(directory) / dll
                if path.is_file():
                    shutil.copy2(path, isolated)
                    break
    else:
        (isolated / toolchain.bspm_selector).touch()
    hidden = {**os.environ, "PATH": str(isolated)}
    missing = run(doctor, env=hidden, expected=1).stdout
    expect("[fail] C++ compiler" in missing and "[fail] static library archiver" in missing,
           "doctor must identify both missing tools")
    lib = workspace / "doctor-library"
    lib.mkdir()
    (lib / "value.cpp").write_text("int value() { return 42; }\n")
    build = build_command(bspm, toolchain, lib, "--lib", "-o", "math")
    run([*build, "--dry-run"], env=hidden)
    error = run(build, env=hidden, expected=1).stdout
    expect(toolchain.bspm_selector in error and "PATH" in error and "Install" in error, "identify missing compiler")
    run(build)
    # Keep the object current so that only the archive command needs to run.
    (lib / "build" / toolchain.profile / toolchain.static_library_name).unlink()
    error = run(build, env=hidden, expected=1).stdout
    expect("ar was not found" in error and "binutils" in error, "explain how to supply the archiver")


def assert_test_runner(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    project = workspace / "test project"
    project.mkdir()
    config = project / "bspm.build"
    command = [bspm, "test", "-c", toolchain.bspm_selector]
    expect("--test" in run([bspm, "help", "test"]).stdout, "test help must explain discovery")
    expect("bspm.build" in run(command, cwd=project, expected=1).stdout, "missing config")

    base = "default app\ntarget app app\ntarget math lib --lib -o math\n"
    tests = (
        "target fails failures --test -o fail-check\n"
        "target math-tests tests --test --depends math -o check\n"
    )
    for folder, source in {
        "app": "#error default app must stay out of test builds\n",
        "lib": "int answer() { return 42; }\n",
        "failures": "int main() { return 7; }\n",
        "tests": (
            "#include <cstdio>\nint answer();\nint main() {\n"
            '    auto* config = std::fopen("bspm.build", "r");\n'
            "    if (!config) return 2;\n    std::fclose(config);\n"
            '#ifdef NDEBUG\n    std::puts("release suite");\n#else\n    std::puts("debug suite");\n#endif\n'
            "    return answer() == 42 ? 0 : 3;\n}\n"
        ),
    }.items():
        (project / folder).mkdir()
        (project / folder / "main.cpp").write_text(source, encoding="utf-8")

    config.write_text(base, encoding="utf-8")
    expect("no --test targets" in run(command, cwd=project, expected=1).stdout, "empty test suite")
    for kind in ("--lib", "--shared", "--header-only --public-include ."):
        config.write_text(f"target bad tests --test {kind}\n", encoding="utf-8")
        expect("requires an executable" in run(command, cwd=project, expected=1).stdout, kind)

    config.write_text(base + tests, encoding="utf-8")
    for args in (["app"], ["unknown"], ["fails", "math-tests"], ["--dry-run"], ["-C"], ["-j"]):
        result = run([*command, *args], cwd=project, expected=1)
        expect("Error:" in result.stdout and "[run]" not in result.stdout, str(args))

    out = run([*command, "--debug", "-j", "2"], cwd=project, expected=1).stdout
    expect("[fail] fails" in out and "fail-check" in out and "exit code 7" in out, out)
    expect(out.index("[run] fails") < out.index("[run] math-tests"), out)
    expect("debug suite" in out and "[pass] math-tests" in out and "1 passed, 1 failed" in out, out)

    named = [*command, "math-tests", "-C", project, "--release", "-v"]
    out = run(named, cwd=workspace).stdout
    expect("release suite" in out and "debug suite" not in out and "1 passed, 0 failed" in out, out)
    expect("[run] fails" not in out, out)
    config.write_text(base + tests + "common --dry-run\n", encoding="utf-8")
    out = run(named, cwd=workspace, expected=1).stdout
    expect("--dry-run" in out and "[run]" not in out, out)

    config.write_text(base + tests, encoding="utf-8")
    (project / "tests/main.cpp").write_text("#error broken test\n", encoding="utf-8")
    out = run([*command, "--release"], cwd=project, expected=1).stdout
    expect("failed to build target 'math-tests'" in out and "[run]" not in out, out)


def assert_msvc_charset(bspm: Path, workspace: Path) -> None:
    app = workspace / "charset"
    (app / "src").mkdir(parents=True)
    (app / "include").mkdir()
    (app / "src/main.cpp").write_text(
        'static_assert(sizeof("\u00e9") == 3);\nint main() {}\n', encoding="utf-8")
    config = app / "bspm.build"
    project = "default app\ntarget app src --depends headers\ntarget headers . --header-only --public-include include"
    config.write_text(project + "\n")
    env = {key: value for key, value in os.environ.items() if key.upper() not in ("CL", "_CL_")}
    command = [bspm, "build", "-c", "msvc"]
    built = run([*command, "-v"], cwd=app, env=env)
    expect("/utf-8" in built.stdout, "MSVC should default to UTF-8 for source and execution")
    run([bspm, "compile-commands", "-c", "msvc"], cwd=app, env=env)
    entry, = json.loads((app / "compile_commands.json").read_text())
    expect(entry["command"].count("/utf-8") == 1, "record the MSVC default once")
    for flag in ("/source-charset:.1252", "-execution-charset:utf-8", "/utf-8"):
        plan = run([*command, "--dry-run", "--compile-flag", flag], cwd=app, env=env).stdout
        expect(flag in plan and plan.count("/utf-8") == int(flag == "/utf-8"), "respect explicit charset")
    for key in ("CL", "_CL_"):
        plan = run([*command, "--dry-run"], cwd=app, env={**env, key: "/nologo /source-charset:utf-8"}).stdout
        expect("/utf-8" not in plan, f"respect {key} charset")
    config.write_text(project + " --public-compile-flag /execution-charset:utf-8\n")
    plan = run([*command, "--dry-run"], cwd=app, env=env).stdout
    expect("/execution-charset:utf-8" in plan and "/utf-8" not in plan, "respect inherited charset")


def assert_dry_run_plans(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    simple = copy_fixture("simple-bin", workspace, suffix="-dry-run")
    simple_result = run(build_command(bspm, toolchain, simple, "--dry-run"))
    expect("command:" in simple_result.stdout, "simple build dry-run should print commands")

    explain_result = run(build_command(bspm, toolchain, simple, "--dry-run", "--explain"))
    expect("units:" in explain_result.stdout, "build --explain should print discovered units")

    flag_result = run(
        build_command(
            bspm,
            toolchain,
            simple,
            "--dry-run",
            "--cxxflag",
            "-DBSPM_DRY_RUN=1",
            "--ldflag",
            "-Wl,--dry-run-flag",
        )
    )
    expect("-DBSPM_DRY_RUN=1" in flag_result.stdout, "dry-run should include user compiler flags")
    expect("-Wl,--dry-run-flag" in flag_result.stdout, "dry-run should include user linker flags")
    aliases = run(build_command(bspm, toolchain, simple, "--dry-run",
                                "--compile-flag", "-DBSPM_DRY_RUN=1", "--link-flag", "-Wl,--dry-run-flag"))
    expect(aliases.stdout == flag_result.stdout, "private flag aliases should produce identical folder commands")

    nested = copy_fixture("nested-module", workspace, suffix="-dry-run")
    nested_result = run(build_command(bspm, toolchain, nested, "--dry-run"))
    expect("command:" in nested_result.stdout, "module build dry-run should print commands")
    if toolchain.name == "gcc":
        expect("-fmodules" not in simple_result.stdout, "plain C++ builds must work without GCC module support")
        expect("-fmodules" in nested_result.stdout, "enable GCC modules for named modules")
        header = copy_fixture("header-unit", workspace, suffix="-dry-run")
        header_result = run(build_command(bspm, toolchain, header, "--dry-run"))
        expect("-fmodules" in header_result.stdout, "enable GCC modules for header units")

    project = copy_fixture("project-config", workspace, suffix="-dry-run")
    project_result = run(build_command(bspm, toolchain, project, "--project", "--dry-run"))
    expect("command:" in project_result.stdout, "project build dry-run should print commands")

    graph_result = run([bspm, "graph", nested, "-c", toolchain.bspm_selector])
    expect("module imports:" in graph_result.stdout, "graph should print module imports")

    run([bspm, "compile-commands", nested, "-c", toolchain.bspm_selector])
    nested_compile_commands = json.loads((nested / "compile_commands.json").read_text())
    expect(len(nested_compile_commands) == 2, "nested compile_commands should include both source units")
    compile_driver = "cl" if toolchain.name == "msvc" else toolchain.bspm_selector
    expect(
        any("main.cpp" in entry["file"] and compile_driver in entry["command"] for entry in nested_compile_commands),
        "nested compile_commands should include the main source compile command",
    )

    project_graph_result = run([bspm, "graph", project, "--project", "-c", toolchain.bspm_selector])
    expect("target order:" in project_graph_result.stdout, "project graph should print target order")

    run([bspm, "compile-commands", project, "--project", "-c", toolchain.bspm_selector])
    project_compile_commands = json.loads((project / "compile_commands.json").read_text())
    expect(len(project_compile_commands) >= 3, "project compile_commands should include dependency and app units")
    expect(
        any("app" in entry["file"] and "main.cpp" in entry["file"] for entry in project_compile_commands),
        "project compile_commands should include the app main source",
    )

    package_consumer = create_registry_package_fixture(workspace, suffix="-dry-run")
    registry = workspace / "test-registry-dry-run"
    stable_package = registry / "packages" / "stable" / "1.0.0"
    shutil.copytree(registry / "packages" / "answer" / "1.0.0", stable_package)
    stable_metadata = stable_package / "bspm.package"
    stable_metadata.write_text(stable_metadata.read_text().replace("package answer", "package stable", 1))
    (registry / "bspm.baseline").write_text(
        "package answer 1.0.0#0\n"
        "package stable 1.0.0#0\n"
    )
    dependencies_path = package_consumer / "bspm.manifest"
    dependencies_path.write_text(dependencies_path.read_text() + "# keep this dependency comment\n")
    run(["git", "add", "bspm.baseline", "packages/stable"], cwd=registry)
    run(["git", "commit", "-m", "Add stable test package"], cwd=registry)

    add_result = run([bspm, "add", "stable", "1.0.0#0", "-C", package_consumer])
    expect("added 'stable 1.0.0#0'" in add_result.stdout, "add should report the exact direct requirement")
    expect("# keep this dependency comment" in dependencies_path.read_text(), "add should preserve manifest comments")
    expect("require stable 1.0.0#0" in dependencies_path.read_text(), "add should append the requirement")
    lock_path = package_consumer / "bspm.lock"
    expect(lock_path.is_file(), "add should resolve dependencies and create bspm.lock")

    manifest_after_add = dependencies_path.read_text()
    lock_after_add = lock_path.read_text()
    duplicate_add_result = run([bspm, "add", "stable", "-C", package_consumer], expected=1)
    expect("already a direct requirement" in duplicate_add_result.stdout, "add should reject duplicate requirements")
    expect(dependencies_path.read_text() == manifest_after_add, "duplicate add should preserve bspm.manifest")
    expect(lock_path.read_text() == lock_after_add, "duplicate add should preserve bspm.lock")

    missing_add_result = run([bspm, "add", "missing", "-C", package_consumer], expected=1)
    expect("no requested version or registry baseline" in missing_add_result.stdout, "failed add should report resolution errors")
    expect(dependencies_path.read_text() == manifest_after_add, "failed add should roll back bspm.manifest")
    expect(lock_path.read_text() == lock_after_add, "failed add should preserve bspm.lock")

    package_result = run(build_command(bspm, toolchain, package_consumer, "--project", "--dry-run"))
    expect("answer.cppm" in package_result.stdout, "package dry-run should compile the registry module target")
    expect("include" in package_result.stdout, "package public includes should propagate to the consumer")
    expect(lock_path.is_file(), "successful package resolution should create bspm.lock")
    lock_contents = lock_path.read_text()
    expect(lock_contents.startswith("format 2\nregistry smoke git "), "new locks should identify the Git registry")
    expect("project project 0.1.0\nrequire answer\n" in lock_contents, "lock the manifest identity and request")
    expect("package answer 1.0.0#0 " in lock_contents, "bspm.lock should pin the package recipe")
    stable_lock_line = next(line for line in lock_contents.splitlines() if line.startswith("package stable "))

    locked_registry_revision = run(["git", "rev-parse", "HEAD"], cwd=registry).stdout.strip()
    expect(locked_registry_revision in lock_contents, "bspm.lock should pin the registry commit")
    (registry / "bspm.baseline").write_text(
        "package answer 2.0.0#0\n"
        "package stable 1.0.0#0\n"
    )
    run(["git", "add", "bspm.baseline"], cwd=registry)
    run(["git", "commit", "-m", "Move test baseline"], cwd=registry)
    (package_consumer / ".bspm" / "registry").rename(package_consumer / ".bspm" / "registry-before-lock")

    install_result = run([bspm, "install", "-C", package_consumer])
    expect("installed dependencies" in install_result.stdout, "install should report successful materialization")
    expect(lock_path.read_text() == lock_contents, "install should preserve an existing lockfile")

    package_graph = run([bspm, "graph", package_consumer, "--project", "-c", toolchain.bspm_selector])
    expect("target order: answer::answer app" in package_graph.stdout, "package target should precede its consumer")

    consumer_manifest = package_consumer / "bspm.build"
    shorthand_manifest = consumer_manifest.read_text()
    consumer_manifest.write_text(shorthand_manifest.replace("@answer", "answer::answer"))
    explicit_graph = run([bspm, "graph", package_consumer, "--project", "-c", toolchain.bspm_selector])
    expect("target order: answer::answer app" in explicit_graph.stdout, "explicit package targets should remain supported")
    consumer_manifest.write_text(shorthand_manifest.replace("@answer", "answer::private"))
    private_result = run(
        [bspm, "graph", package_consumer, "--project", "-c", toolchain.bspm_selector],
        expected=1,
    )
    expect("unexported package target 'answer::private'" in private_result.stdout, "private package targets should be rejected")
    consumer_manifest.write_text(shorthand_manifest)
    cached_registry_revision = run(
        ["git", "rev-parse", "HEAD"], cwd=package_consumer / ".bspm" / "registry"
    ).stdout.strip()
    expect(cached_registry_revision == locked_registry_revision, "bspm.lock should restore the pinned registry commit")

    run([bspm, "compile-commands", package_consumer, "--project", "-c", toolchain.bspm_selector])
    package_compile_commands = json.loads((package_consumer / "compile_commands.json").read_text())
    expect(
        any("answer.cppm" in entry["file"] for entry in package_compile_commands),
        "package compile_commands should include registry module sources",
    )

    version_one = registry / "packages" / "answer" / "1.0.0"
    version_two = registry / "packages" / "answer" / "2.0.0"
    shutil.copytree(version_one, version_two)
    package_metadata = version_two / "bspm.package"
    package_metadata.write_text(
        package_metadata.read_text().replace("version 1.0.0", "version 2.0.0") + "require helper\n"
    )
    helper_package = registry / "packages" / "helper" / "1.0.0"
    shutil.copytree(version_one, helper_package)
    helper_metadata = helper_package / "bspm.package"
    helper_metadata.write_text(helper_metadata.read_text().replace("package answer", "package helper", 1))
    (registry / "bspm.baseline").write_text(
        "package answer 2.0.0#0\n"
        "package helper 1.0.0#0\n"
        "package stable 1.0.0#0\n"
    )
    run(["git", "add", "bspm.baseline", "packages/answer/2.0.0", "packages/helper"], cwd=registry)
    run(["git", "commit", "-m", "Publish answer 2.0.0"], cwd=registry)

    named_update_result = run([bspm, "update", "answer", "-C", package_consumer])
    expect("updated 'answer'" in named_update_result.stdout, "named update should report its package closure")
    named_lock_contents = lock_path.read_text()
    expect("package answer 2.0.0#0 " in named_lock_contents, "named update should select the latest baseline")
    expect("package helper 1.0.0#0 " in named_lock_contents, "named update should include new transitive packages")
    expect(stable_lock_line in named_lock_contents, "named update should preserve unrelated locked packages")

    missing_update_result = run([bspm, "update", "missing", "-C", package_consumer], expected=1)
    expect("not a direct requirement" in missing_update_result.stdout, "named updates should require a direct dependency")
    expect(lock_path.read_text() == named_lock_contents, "a failed named update should preserve bspm.lock")

    dependencies_path.write_text(dependencies_path.read_text().replace("require answer", "require answer 1.0.0#1"))
    revision_result = run(
        build_command(bspm, toolchain, package_consumer, "--project", "--dry-run"),
        expected=1,
    )
    expect("bspm.lock is out of date" in revision_result.stdout, "package recipe revisions should be exact")

    dependencies_path.write_text(dependencies_path.read_text().replace("require answer 1.0.0#1", "require answer"))
    lock_path.write_text("not a lock\n")
    invalid_lock = lock_path.read_bytes()
    invalid_update = run([bspm, "update", "-C", package_consumer], expected=1)
    expect("bspm.lock" in invalid_update.stdout, "full update must diagnose an unknown lock")
    expect(lock_path.read_bytes() == invalid_lock, "full update must preserve an unknown lock")
    lock_path.write_text(lock_contents)
    full_update_result = run([bspm, "update", "-C", package_consumer])
    expect("updated all dependencies" in full_update_result.stdout, "full update should report success")
    expect(
        "package answer 2.0.0#0 " in lock_path.read_text(),
        "full update should replace a valid but stale lockfile",
    )

    alternate_registry = workspace / "alternate-test-registry-dry-run"
    shutil.copytree(registry, alternate_registry, ignore=shutil.ignore_patterns(".git"))
    run(["git", "init"], cwd=alternate_registry)
    run(["git", "config", "user.name", "bspm smoke"], cwd=alternate_registry)
    run(["git", "config", "user.email", "bspm-smoke@example.invalid"], cwd=alternate_registry)
    run(["git", "add", "."], cwd=alternate_registry)
    run(["git", "commit", "-m", "Create alternate test registry"], cwd=alternate_registry)
    dependencies_path.write_text(dependencies_path.read_text().replace(registry.as_uri(), alternate_registry.as_uri()))
    run([bspm, "update", "-C", package_consumer])
    expect(
        f"registry-source {alternate_registry.as_uri()}\n" in lock_path.read_text(),
        "full update should safely switch the cached registry origin",
    )

    manifest_before_failed_remove = dependencies_path.read_text()
    lock_before_failed_remove = lock_path.read_text()
    failed_remove_result = run([bspm, "remove", "answer", "-C", package_consumer], expected=1)
    expect("unknown package alias '@answer'" in failed_remove_result.stdout, "remove should validate project consumers")
    expect(dependencies_path.read_text() == manifest_before_failed_remove, "failed remove should restore bspm.manifest")
    expect(lock_path.read_text() == lock_before_failed_remove, "failed remove should preserve bspm.lock")

    dependencies_path.write_text(
        dependencies_path.read_text().replace(
            "require stable 1.0.0#0\n",
            "require \\\n    stable 1.0.0#0 # remove this logical directive\n",
        )
    )
    remove_result = run([bspm, "remove", "stable", "-C", package_consumer])
    expect("removed 'stable'" in remove_result.stdout, "remove should report the removed requirement")
    expect("stable" not in dependencies_path.read_text(), "remove should delete a continued requirement")
    expect("# keep this dependency comment" in dependencies_path.read_text(), "remove should preserve unrelated comments")
    expect("package stable " not in lock_path.read_text(), "remove should prune the package from bspm.lock")
    expect("package helper 1.0.0#0 " in lock_path.read_text(), "remove should retain reachable transitive packages")

    implicit_consumer = create_implicit_registry_package_fixture(workspace, suffix="-implicit-dry-run")
    implicit_add = run([bspm, "add", "answer"], cwd=implicit_consumer)
    expect("added 'answer'" in implicit_add.stdout, "add should support simple projects without bspm.build")
    expect("require answer" in (implicit_consumer / "bspm.manifest").read_text(), "add should update the simple manifest")
    expect((implicit_consumer / "bspm.lock").is_file(), "add should lock simple-project dependencies")

    (implicit_consumer / ".bspm" / "should-not-build.cpp").write_text("int package_cache_probe;\n")

    implicit_build = run(
        [bspm, "build", "--dry-run", "-c", toolchain.bspm_selector],
        cwd=implicit_consumer,
    )
    expect("answer.cppm" in implicit_build.stdout, "simple builds should plan their package default targets")
    expect("main.cpp" in implicit_build.stdout, "simple builds should retain their implicit application target")
    expect(
        "should-not-build.cpp" not in implicit_build.stdout,
        "simple source discovery should exclude the package cache",
    )

    implicit_graph = run([bspm, "graph", "-c", toolchain.bspm_selector], cwd=implicit_consumer)
    expect(
        "target order: answer::answer app" in implicit_graph.stdout,
        "simple dependency targets should precede the implicit app",
    )

    run([bspm, "compile-commands", "-c", toolchain.bspm_selector], cwd=implicit_consumer)
    implicit_compile_commands = json.loads((implicit_consumer / "compile_commands.json").read_text())
    expect(
        any("answer.cppm" in entry["file"] for entry in implicit_compile_commands),
        "simple compile_commands should include package targets",
    )
    expect(
        any(entry["file"].endswith("main.cpp") for entry in implicit_compile_commands),
        "simple compile_commands should include the implicit app",
    )

    implicit_remove = run([bspm, "remove", "answer"], cwd=implicit_consumer)
    expect("removed 'answer'" in implicit_remove.stdout, "remove should support simple projects")
    expect("require answer" not in (implicit_consumer / "bspm.manifest").read_text(), "remove should update the manifest")
    expect(not (implicit_consumer / "bspm.lock").exists(), "removing the last simple dependency should prune the lock")


def assert_simple_binary(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    fixture = copy_fixture("simple-bin", workspace)
    run(build_command(bspm, toolchain, fixture))
    incremental_result = run(build_command(bspm, toolchain, fixture, "-v"))
    expect("up to date:" in incremental_result.stdout, "second simple build should skip up-to-date steps")
    result = run([bspm, "run", fixture])
    expect(result.stdout.strip() == "simple-bin: ok", "simple binary should run")

    spaced_fixture = copy_fixture("simple-bin", workspace, suffix="-with spaces")
    run(build_command(bspm, toolchain, spaced_fixture))
    spaced_result = run([bspm, "run", spaced_fixture])
    expect(spaced_result.stdout.strip() == "simple-bin: ok", "simple binary should build and run from a path with spaces")


def assert_lock_migration(bspm: Path, workspace: Path) -> None:
    registry = workspace / "lock registry"
    registry.mkdir()
    (registry / "bspm.registry").write_text("registry fixture\nformat 1\n")
    baseline = registry / "bspm.baseline"
    baseline.write_text("package api 1.0.0#2\n")
    app = workspace / "locked project"
    app.mkdir()
    manifest = app / "bspm.manifest"
    header = "format 1\npackage demo\nversion 0.1.0\n"
    manifest.write_text(header + "require api\n")
    path = app / "bspm.lock"
    staging = app / ".bspm.lock.tmp"
    lock = [bspm, "lock", "-C", app, "--registry", registry]
    resolve = [bspm, "resolve", app, "--registry", registry, "--locked"]

    def package(name: str, version: str, revision: int, commit: str, edges: str = "") -> str:
        folder = registry / "packages" / name / version
        folder.mkdir(parents=True)
        source = f"source git https://example.invalid/{name}.git\nsource-revision {commit}\n"
        (folder / "bspm.package").write_text(
            f"package {name}\nversion {version}\npackage-revision {revision}\n{source}build registry bspm.recipe\n{edges}"
        )
        recipe = f"project {name}\ntarget {name} . --lib\n"
        (folder / "bspm.recipe").write_bytes(recipe.replace("\n", "\r\n").encode())
        fingerprint = 14695981039346656037
        for byte in recipe.replace("\n", "\0").encode():
            fingerprint = (fingerprint ^ byte) * 1099511628211 % (1 << 64)
        return (f"package {name} {version}#{revision}\n{source}build registry packages/{name}/{version}/bspm.recipe\n"
                f"recipe-fingerprint {fingerprint:016x}\n{edges}")

    core = package("core", "1.1.0", 4, "1" * 40)
    api = package("api", "1.0.0", 2, "2" * 40, "dependency core >=1.0.0,<2.0.0\n")
    package("core", "1.3.0", 0, "3" * 40)
    package("api", "2.0.0", 0, "4" * 40)
    for command in (resolve, [*lock, "--check"], [*lock, "--migrate"], [*lock, "--check", "--update"],
                    [*lock, "--locked"], [*lock, "--migrate", "--update"], [*resolve, "--update"]):
        run(command, expected=1)
    expect(not path.exists(), "strict checks and invalid combinations must not create a lock")

    legacy = "# old lock\nformat 1\nregistry fixture\nproject demo 0.1.0\n  dependency api\n\n" + core + api
    path.write_bytes(legacy.replace("\n", "\r\n").encode())
    saved = path.read_bytes(), path.stat().st_mtime_ns
    baseline.write_text("package api 2.0.0#0\n")
    before = run(resolve).stdout
    expect("package core 1.1.0#4" in before and "package api 1.0.0#2" in before, "retain both legacy pins")
    run(lock)
    run([*lock, "--check"])
    run([*lock, "--update"], expected=1)
    expect((path.read_bytes(), path.stat().st_mtime_ns) == saved, "preserve legacy bytes, comments and timestamps")

    def reject_edit(target: Path, old: bytes, new: bytes) -> None:
        original = target.read_bytes()
        expect(old in original, "fixture edit must change the input")
        target.write_bytes(original.replace(old, new))
        expected = path.read_bytes(), path.stat().st_mtime_ns
        for command in (resolve, [*lock, "--check"], [*lock, "--migrate"]):
            run(command, expected=1)
            expect((path.read_bytes(), path.stat().st_mtime_ns) == expected, "reject drift without replacing the lock")
        target.write_bytes(original)

    record = registry / "packages/core/1.1.0/bspm.package"
    recipe = record.parent / "bspm.recipe"
    reject_edit(recipe, b"project core", b"project changed")
    reject_edit(record, b"core.git", b"replacement.git")
    reject_edit(record, b"1" * 40, b"9" * 40)
    reject_edit(record, b"package-revision 4", b"package-revision 5")
    reject_edit(manifest, b"require api", b"require api ^1.0.0")
    reject_edit(path, b"registry fixture", b"registry fixture " + b"a" * 40)
    reject_edit(path, b"dependency core", b"dependency absent")
    record.rename(record.with_suffix(".missing"))
    run([*lock, "--migrate"], expected=1)
    record.with_suffix(".missing").rename(record)
    staging.mkdir()
    run([*lock, "--migrate"], expected=1)
    expect(staging.is_dir() and path.read_bytes() == saved[0], "respect concurrent staging and missing records")
    staging.rmdir()
    if os.name == "nt":
        path.chmod(0o444)
        try:
            run([*lock, "--migrate"], expected=1)
            expect(not staging.exists() and path.read_bytes() == saved[0], "failed replacement must clean up")
        finally:
            path.chmod(0o666)

    run([*lock, "--migrate"])
    migrated = path.read_bytes()
    expect(migrated.startswith(b"format 2\nregistry fixture local\n") and b"\r" not in migrated, "local snapshot")
    expect(migrated.count(b"recipe-fingerprint ") == 2 and b"dependency core >=1.0.0,<2.0.0" in migrated,
           "preserve transitive edges and recipe fingerprints")
    expect(b"project demo 0.1.0\nrequire api\n" in migrated, "canonical identity and direct requirements")
    for old in (migrated.replace(b"project demo 0.1.0", b"project anonymous"),
                b"".join(row for row in migrated.splitlines(True) if not row.startswith(b"registry-source "))
                .replace(b"require api", b"dependency api")):
        path.write_bytes(old)
        expect(run(resolve).stdout == before, "inspect old format 2 pins using the new manifest")
        run([bspm, "update", "-C", app], expected=1)
        expect(path.read_bytes() == old, "an ordinary update must not replace a legacy lock")
        run([*lock, "--migrate"])
        expect(path.read_bytes() == migrated, "explicit migration preserves the original graph")
    run([*lock, "--migrate"])
    expect(path.read_bytes() == migrated, "repeated migration is a no-op")
    expect(run(resolve).stdout == before, "migration must preserve all selected package and source revisions")
    run([*lock, "--check"])
    reject_edit(recipe, b"target core", b"target changed")
    reject_edit(path, b"registry fixture local", b"registry other local")
    reject_edit(path, b"package api", b"package core")
    reject_edit(path, b"source git", b"unknown git")
    reject_edit(path, b"format 2", b"format 99")
    recipe.write_bytes(recipe.read_bytes().replace(b"\r\n", b"\n"))
    run([*lock, "--check"])
    manifest.write_text(header + "require missing\n")
    run([*lock, "--update"], expected=1)
    expect(path.read_bytes() == migrated, "failed refresh must keep format 2")
    manifest.write_text(header + "require api\n")
    run([*lock, "--update"])
    expect("package api 2.0.0#0" in run(resolve).stdout and "core" not in path.read_text(), "explicit refresh")
    path.unlink()
    run(lock)
    run([*lock, "--check"])
    source_record = registry / "packages/api/2.0.0/bspm.package"
    source_record.write_text(source_record.read_text().replace("build registry bspm.recipe", "build source bspm.build"))
    run([*lock, "--check"], expected=1)
    run([*lock, "--update"])
    run([*lock, "--check"])
    expect("build source bspm.build" in path.read_text() and "recipe-fingerprint" not in path.read_text(),
           "a pinned source commit covers its own recipe without checking out sources")
    manifest.write_text(header)
    run([*lock, "--update"])
    run([*lock, "--check"])
    expect("package " not in path.read_text(), "an empty manifest can lock an empty graph")
    # MSYS2 Python can mix separators in paths returned by Path.iterdir().
    entries = set(os.listdir(app))
    expect(entries == {manifest.name, path.name},
           f"lock and resolve must never install dependencies, found {sorted(entries)}")


def assert_git_lock_migration(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    app = create_registry_package_fixture(workspace, suffix="-lock")
    registry = workspace / "test-registry-lock"
    revision = run(["git", "rev-parse", "HEAD"], cwd=registry).stdout.strip()
    source = run(["git", "rev-parse", "HEAD"], cwd=workspace / "answer-package-source-lock").stdout.strip()
    deps = app / "bspm.manifest"
    deps.write_text("format 1\npackage app\nversion 0.1.0\nregistry ../test-registry-lock\nrequire answer >=1.0.0 <2.0.0\n")
    lock = [bspm, "lock", app]
    path = app / "bspm.lock"
    for command in (["install", "-C", app], ["build", app, "--project", "--dry-run"],
                    ["graph", app, "--project"], ["compile-commands", app, "--project"]):
        run([bspm, *command, "--locked"], expected=1)
    expect(not path.exists() and not (app / ".bspm").exists(), "fail before restoring a missing lock")
    deps.write_text("format 1\npackage app\nversion 0.1.0\nregistry https://example.invalid/unavailable.git\nrequire answer\n")
    for command in (["install", "-C", app], ["graph", app, "--project"], ["compile-commands", app, "--project"]):
        miss = run([bspm, *command, "--offline"],
                   expected=1, env={**os.environ, "GIT_ALLOW_PROTOCOL": ""})
        expect("registry" in miss.stdout and "fetch registry" not in miss.stdout, "offline planning must not fetch")

    extra = registry / "packages/answer/2.0.0"
    shutil.copytree(registry / "packages/answer/1.0.0", extra)
    record = extra / "bspm.package"
    record.write_text(record.read_text().replace("version 1.0.0", "version 2.0.0"))
    deps.write_text("format 1\npackage app\nversion 0.1.0\nregistry ../test-registry-lock\nrequire answer 2.0.0\n")
    run(lock, expected=1)
    expect(not path.exists(), "a Git lock must not reference untracked registry records")
    deps.write_text("format 1\npackage app\nversion 0.1.0\nregistry ../test-registry-lock\nrequire answer >=1.0.0 <2.0.0\n")

    legacy = (f"format 1\nregistry ../test-registry-lock {revision}\npackage answer 1.0.0#0 {source}\n").encode()
    path.write_bytes(legacy)
    resolve = [bspm, "resolve", "--locked", app]
    original = run(resolve).stdout
    run([*lock, "--check"])
    expect(path.read_bytes() == legacy, "read-only Git checks preserve format 1")
    recipe = registry / "packages/answer/1.0.0/bspm.recipe"
    saved = recipe.read_bytes()
    recipe.write_bytes(saved + b"# uncommitted recipe\n")
    run([*lock, "--migrate"], expected=1)
    for args in (["build"], ["build", "--dry-run"], ["graph"], ["compile-commands"]):
        result = run([bspm, args[0], app, "--project", *args[1:]], expected=1)
        expect("pinned registry revision" in result.stdout, "verify Git recipes even without --locked")
    expect(not (app / ".bspm").exists(), "dirty recipes must never seed an offline snapshot")
    expect(path.read_bytes() == legacy, "a Git pin must cover uncommitted recipe changes")
    recipe.write_bytes(saved)
    offline = workspace / "git-offline"
    shutil.copytree(app, offline)
    run(build_command(bspm, toolchain, offline, "--project", "--dry-run"))
    moved = registry.rename(workspace / "hidden-registry")
    run(build_command(bspm, toolchain, offline, "--project", "--locked", "--offline", "--dry-run"))
    expect((offline / "bspm.lock").read_bytes() == legacy, "a verified Git snapshot works offline")
    moved.rename(registry)
    path.write_bytes(legacy.replace(source.encode(), b"0" * 40))
    run([*lock, "--migrate"], expected=1)
    expect(b"0" * 40 in path.read_bytes(), "reject stale source commit")
    path.write_bytes(legacy)
    run([*lock, "--migrate"])
    converted = path.read_bytes()
    expect(f"registry smoke git {revision}\n".encode() in converted and b"require answer >=1.0.0,<2.0.0" in converted,
           "migration retains the registry commit and normalizes requests")
    expect(original == run(resolve).stdout, "locked version, revision and source pin survive migration")
    deps.write_text(deps.read_text().replace(" <2.0.0", ",<2.0.0"))
    run([*lock, "--check"])
    recipe.write_bytes(saved + b"# drift\n")
    run([bspm, "install", "--locked", "-C", app], expected=1)
    expect(not (app / ".bspm").exists(), "detect stale recipes before materializing sources")
    recipe.write_bytes(saved)
    for broken in (converted + b"project other 0.1.0\n", converted.replace(b"format 2", b"format 99"),
                   converted.replace(b"require answer", b"unknown answer")):
        path.write_bytes(broken)
        run([bspm, "update", "-C", app], expected=1)
        run([*lock, "--update"], expected=1)
        expect(path.read_bytes() == broken, "updates cannot replace malformed or mixed layouts")
    path.write_bytes(converted)
    run([bspm, "install", "--locked", "-C", app])
    run(build_command(bspm, toolchain, app, "--project", "--locked", "--dry-run"))
    expect(path.read_bytes() == converted, "locked install never rewrites format 2")
    path.write_bytes(legacy)
    run([bspm, "update", "-C", app])
    expect(path.read_bytes().startswith(b"format 1\n"), "ordinary updates must not implicitly migrate")


def assert_manifest_resolution(bspm: Path, workspace: Path) -> None:
    # Metadata only. Neither the registry nor the unavailable sources are Git checkouts.
    registry = workspace / "local index"
    registry.mkdir()
    (registry / "bspm.registry").write_text("registry shared\nformat 1\n")
    baseline = registry / "bspm.baseline"
    baseline.write_text("package core 1.2.3#0\n")
    project = workspace / "resolver"
    project.mkdir()
    manifest = project / "bspm.manifest"
    deps = project / "bspm.deps"
    header = "format 1\npackage demo\nversion 0.1.0\n"
    command = [bspm, "resolve", project, "--registry", registry]
    (project / ".dependencies").touch()

    def record(name: str, version: str, edges: str = "") -> Path:
        write_semver_registry_package(registry, workspace / "missing", "1" * 40, name, version, [])
        path = registry / "packages" / name / version / "bspm.package"
        path.write_text(path.read_text() + edges)
        return path

    def inspect(expected: int = 0) -> str:
        def snapshot() -> dict[Path, bytes | None]:
            return {p: p.read_bytes() if p.is_file() else None for p in project.rglob("*")}

        before = snapshot()
        output = run(command, expected=expected).stdout
        expect(snapshot() == before, "resolve should never change the project, lock or caches")
        return output

    for version in ("0.0.0", "0.0.1", "0.0.2", "0.2.1", "0.2.5", "0.3.0",
                    "1.2.3", "1.2.8", "1.10.0", "1.9.1", "2.0.0", "3.0.0-rc.1", "3.0.0-rc.10"):
        record("core", version)
    (registry / "packages" / "core" / "9.0.0").mkdir()
    for constraint, version in [
        ("", "1.2.3"), ("1.2.3#0", "1.2.3"), ("*", "2.0.0"), ("^1.2.3", "1.10.0"),
        ("~1.2.3", "1.2.8"), ("^0.2.1", "0.2.5"), ("^0.0.1", "0.0.1"), ("^0.0.0", "0.0.0"),
        (">=1.2.3,<1.10.0", "1.9.1"), (">1.2.3 <=1.2.8", "1.2.8"), ("<0.2.1", "0.0.2"),
        (">=1.2.3 , <1.10.0", "1.9.1"),
        (">=2.0.0", "2.0.0"), ("<=1.2.3", "1.2.3"), (">=3.0.0-rc.1, <3.0.0", "3.0.0-rc.10"),
    ]:
        manifest.write_text(header + f"require core {constraint}\n")
        expect(f"package core {version}#0\n" in inspect(), f"manifest selection for {constraint!r}")

    for bad in (">=", "~1.2", "^1.0.0#0", ">1.0.0,", "<1.0.0,,>0.0.1", ">>1.0.0", "*#2", "^1.0.0 || ^2.0.0"):
        manifest.write_text(header + f"require core {bad}\n")
        expect("invalid package constraint" in inspect(1), f"reject malformed constraint {bad}")
    for bad in ("format 2\n", "format 1\nversion 1.0.0\n", "format 1\npackage demo\n",
                header + "dependency core\n", header + "registry x\nregistry y\n", header + "version 1.0.0\n", header + "require demo\n",
                header + "require core\nrequire core ^1.0.0\n", "package demo\n" + header):
        manifest.write_text(bad)
        expect("bspm.manifest" in inspect(1), "reject invalid manifest")
    huge = "18446744073709551616"
    record("large", f"{huge}.1.2")
    manifest.write_text(header + f"require large ^{huge}.0.0\n")
    expect(f"package large {huge}.1.2#0" in inspect(), "avoid overflowing core versions and caret bounds")

    record("left", "1.0.0", "dependency core ^1.2.3\n")
    right = record("right", "1.0.0", "require core <1.9.0\n")
    manifest.write_text(header + "require right 1.0.0\nrequire left 1.0.0\n")
    graph = inspect()
    expect(graph.count("package core 1.2.8#0") == 1, "intersect requirements from both registry dialects")
    expect(graph.index("package core") < graph.index("package left"), "dependencies precede consumers")
    manifest.write_text(header + "require left 1.0.0\nrequire right 1.0.0\n")
    expect(inspect() == graph, "manifest declaration order should not change the result")
    deps.write_text('registry "../local index"\nrequire left 1.0.0\nrequire right 1.0.0\n')
    expect("bspm.deps" in inspect(1), "reject two sources of dependency declarations")
    deps.unlink()
    manifest.write_text(header + 'registry "../local index"\nrequire left 1.0.0\nrequire right 1.0.0\n')
    expect(run([bspm, "resolve", "-C", project]).stdout == graph, "manifest registry selection")
    saved = manifest.read_bytes(), manifest.stat().st_mtime_ns
    expect("cannot depend on itself" in run([bspm, "add", "demo", "-C", project], expected=1).stdout,
           "reject adding the project as its own dependency")
    expect((manifest.read_bytes(), manifest.stat().st_mtime_ns) == saved, "reject self-dependencies before editing")
    manifest.write_text(header + "require left 1.0.0\nrequire right 1.0.0\n")
    original = right.read_text().replace("require core <1.9.0\n", "")
    right.write_text(original + "require core\n")
    expect("package core 1.2.3#0" in inspect(), "a bare request constrains the entire graph")
    baseline.write_text("package core 1.2.8#0\n")
    expect("package core 1.2.8#0" in inspect(), "fresh resolution follows a moving baseline")
    right.write_text(original + "require core >=2.0.0\n")
    failure = inspect(1)
    for path in ("demo -> left requires core ^1.2.3", "demo -> right requires core >=2.0.0"):
        expect(path in failure, f"missing conflict path {path}")
    right.write_text(original + "require core\ndependency core\n")
    expect("more than once" in inspect(1), "reject duplicate edges across dialects")

    record("addon", "1.0.0", "require core ~1.2.3\n")
    record("obsolete", "1.0.0")
    newer = record("addon", "1.1.0")
    template = newer.read_text()
    manifest.write_text(header + "require addon ^1.0.0\nrequire core 1.2.8#0\n")
    for edges in ("dependency obsolete 1.0.0\nrequire core ^2.0.0\n", "dependency missing ^9.0.0\n",
                  "dependency demo\n", "require addon 1.1.0\n"):
        newer.write_text(template + edges)
        graph = inspect()
        expect("package addon 1.0.0#0" in graph and "obsolete" not in graph, "discard failed candidate subtree")
    newer.write_text(template + "dependency demo\n")
    manifest.write_text(header + "require addon 1.1.0\n")
    expect("demo -> addon -> demo" in inspect(1), "show cycle through the project")
    for recipe in ("missing.bspm", "../1.0.0/bspm.recipe"):
        newer.write_text(template.replace("build registry bspm.recipe", f"build registry {recipe}"))
        expect("package build recipe" in inspect(1), "require a local recipe inside the selected version")
    newer.write_text(template.replace("1" * 40, "1" * 64))
    expect("40-digit" in inspect(1), "diagnose unsupported Git object formats")
    newer.write_text("package addon\n")
    expect("unsupported package metadata" in inspect(1), "malformed records are hard failures")


def assert_semantic_version_resolution(bspm: Path, workspace: Path) -> None:
    consumer, registry, source, source_revision = create_semver_registry_fixture(workspace)
    lock_path = consumer / "bspm.lock"
    dependencies_path = consumer / "bspm.manifest"

    run([bspm, "update", "-C", consumer])
    lock_contents = lock_path.read_text()
    expect(
        "package chooser 1.0.0#0 " in lock_contents,
        "the solver should backtrack from the newest incompatible root package",
    )
    expect("package right 1.0.0#0 " in lock_contents, "caret constraints should select a compatible root")
    expect(
        "package leaf 1.5.0#0 " in lock_contents,
        "intersected caret and tilde constraints should select the highest compatible leaf",
    )

    search_result = run([bspm, "search", "LEA", "-C", consumer])
    expect("PACKAGE\tBASELINE\tLATEST\tLOCKED" in search_result.stdout, "search should print version columns")
    expect(
        "leaf\t1.5.0#0\t2.0.0#0\t1.5.0#0" in search_result.stdout,
        "search should be case-insensitive and show baseline, latest, and locked versions",
    )

    all_search_result = run([bspm, "search", "-C", consumer])
    expect("addon\t2.0.0#0\t2.0.0#0\t-" in all_search_result.stdout, "empty search should list packages")

    info_result = run([bspm, "info", "chooser", "-C", consumer])
    expect("package: chooser" in info_result.stdout, "info should identify the requested package")
    expect("2.0.0#0 [latest] [baseline]" in info_result.stdout, "info should label latest and baseline versions")
    expect("leaf ^2.0.0" in info_result.stdout, "info should show transitive package requirements")
    missing_info = run([bspm, "info", "missing", "-C", consumer], expected=1)
    expect("was not found" in missing_info.stdout, "info should diagnose unknown packages")

    add_result = run([bspm, "add", "addon", "^1.0.0", "-C", consumer])
    expect("added 'addon ^1.0.0'" in add_result.stdout, "add should accept semantic-version constraints")
    expect("require addon ^1.0.0" in dependencies_path.read_text(), "add should preserve the requested constraint")
    lock_after_add = lock_path.read_text()
    expect("package addon 1.2.0#0 " in lock_after_add, "caret constraints should select the newest compatible version")

    write_semver_registry_package(registry, source, source_revision, "leaf", "1.5.1", [])
    run(["git", "add", "packages/leaf/1.5.1"], cwd=registry)
    run(["git", "commit", "-m", "Publish compatible leaf update"], cwd=registry)

    run([bspm, "install", "-C", consumer])
    expect(lock_path.read_text() == lock_after_add, "install should keep exact locked versions after registry updates")

    lock_before_outdated = lock_path.read_text()
    outdated_result = run([bspm, "outdated", "-C", consumer])
    expect(
        "PACKAGE\tCURRENT\tCOMPATIBLE\tLATEST\tCONSTRAINT" in outdated_result.stdout,
        "outdated should print comparison columns",
    )
    expect(
        "leaf\t1.5.0#0\t1.5.1#0\t2.0.0#0\t<transitive>" in outdated_result.stdout,
        "outdated should distinguish compatible and unconstrained latest transitive versions",
    )
    expect(
        "addon\t1.2.0#0\t1.2.0#0\t2.0.0#0\t^1.0.0" in outdated_result.stdout,
        "outdated should show a direct constraint that blocks the latest version",
    )
    expect(lock_path.read_text() == lock_before_outdated, "outdated should not rewrite bspm.lock")

    addon_lock_line = next(line for line in lock_after_add.splitlines() if line.startswith("package addon "))
    run([bspm, "update", "narrow", "-C", consumer])
    updated_lock = lock_path.read_text()
    expect("package leaf 1.5.1#0 " in updated_lock, "a named update should refresh its compatible transitive closure")
    expect(addon_lock_line in updated_lock, "a named update should preserve unrelated locked packages")

    dependencies_path.write_text(dependencies_path.read_text().replace("require narrow ^1.0.0", "require narrow ^2.0.0"))
    lock_before_conflict = lock_path.read_text()
    conflict_result = run([bspm, "update", "-C", consumer], expected=1)
    expect("cannot resolve package 'leaf'" in conflict_result.stdout, "incompatible ranges should identify the package")
    expect(
        "project -> right requires leaf ^1.5.0" in conflict_result.stdout,
        "conflict diagnostics should show one dependency chain",
    )
    expect(
        "project -> narrow requires leaf ^2.0.0" in conflict_result.stdout,
        "conflict diagnostics should show the incompatible dependency chain",
    )
    expect(lock_path.read_text() == lock_before_conflict, "failed range resolution should preserve bspm.lock")


def commit_fixture(directory: Path) -> str:
    run(["git", "init", "-q"], cwd=directory)
    run(["git", "add", "."], cwd=directory)
    run(["git", "-c", "user.name=Fixture", "-c", "user.email=test@example.invalid",
         "commit", "--no-gpg-sign", "-qm", "Local package fixture"], cwd=directory)
    return run(["git", "rev-parse", "HEAD"], cwd=directory).stdout.strip()


def assert_recipe_revision(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    env = {**os.environ, "GIT_ALLOW_PROTOCOL": "file", "GIT_TERMINAL_PROMPT": "0"}
    source = workspace / "revision-source"
    (source / "src").mkdir(parents=True)
    (source / "src/package.cpp").write_text("int answer() { return 42; }\n")
    (source / "src/updated.cpp").write_text("int answer() { return 43; }\n")
    upstream = commit_fixture(source)

    registry = workspace / "revision-registry"
    write_semver_registry_package(registry, source, upstream, "answer", "1.0.0", [])
    (registry / "bspm.registry").write_text("registry smoke\nformat 1\n")
    baseline = registry / "bspm.baseline"
    baseline.write_text("package answer 1.0.0#0\n")
    original = commit_fixture(registry)

    project = workspace / "revision-project"
    project.mkdir()
    (project / "bspm.manifest").write_text(
        f'format 1\npackage app\nversion 0.1.0\nregistry "{registry.as_uri()}"\nrequire answer\n'
    )
    (project / "main.cpp").write_text('#include <cstdio>\nint answer();\nint main() { std::printf("%d\\n", answer()); }\n')
    run([bspm, "install"], cwd=project, env=env)
    pinned = (project / "bspm.lock").read_bytes()

    package = registry / "packages/answer/1.0.0"
    recipe = package / "bspm.recipe"
    recipe.write_text(recipe.read_text().replace("src/package.cpp", "src/updated.cpp"))
    record = package / "bspm.package"
    record.write_text(record.read_text().replace("package-revision 0", "package-revision 1"))
    stale = run([bspm, "registry", "validate", registry], expected=1, env=env)
    expect("baseline 'answer 1.0.0#0' does not reference an available package version" in stale.stdout,
           "a recipe revision bump must invalidate the stale baseline for the same version")
    baseline.write_text("package answer 1.0.0#1\n")
    updated = commit_fixture(registry)

    # A fresh consumer must fetch the old registry commit even though HEAD now points to #1.
    cold = workspace / "revision-cold"
    shutil.copytree(project, cold, ignore=shutil.ignore_patterns(".bspm"))
    lock = cold / "bspm.lock"

    def check_consumer(commit: str, revision: int, output: str) -> None:
        before = lock.read_bytes()
        lines = before.decode().splitlines()
        expect(f"registry smoke git {commit}" in lines, "lock must pin the selected registry commit")
        expect(f"package answer 1.0.0#{revision} {upstream}" in lines, "only the recipe revision should change")
        run(build_command(bspm, toolchain, "--locked", "--offline"), cwd=cold, env=env)
        result = run([bspm, "run"], cwd=cold, env=env)
        expect(result.stdout.strip() == output, f"expected recipe #{revision} to produce {output}, got {result.stdout!r}")
        expect(lock.read_bytes() == before, "building and running must preserve the lock")

    run([bspm, "install", "--locked"], cwd=cold, env=env)
    expect(lock.read_bytes() == pinned, "cold install must preserve the original lock")
    check_consumer(original, 0, "42")
    run([bspm, "update", "answer"], cwd=cold, env=env)
    check_consumer(updated, 1, "43")


def assert_package_publish(bspm: Path, workspace: Path, toolchain: Toolchain, level: Level) -> None:
    registry = workspace / "publish registry"
    registry.mkdir()
    (registry / "bspm.registry").write_text("registry local\nformat 1\n")
    baseline = registry / "bspm.baseline"
    baseline.write_bytes(b"\xef\xbb\xbf# Stable pins\r\n")
    stage = registry / ".bspm.publish.tmp"
    sources = workspace / "publish mirrors"
    base = sources / "base"
    (base / "include").mkdir(parents=True)
    (base / "include/base.hpp").write_text("int base();\n")
    (base / "base.cc").write_text("int value() { return 40; }\n")
    (base / "base.cpp").write_text("int value(); int base() { return value(); }\n")
    (base / "bspm.manifest").write_text("format 1\npackage base\nversion 1.2.0\n")
    (base / "bspm.recipe").write_text(
        "target base . --lib -o base --source base.cc base.cpp --public-include include\n"
    )
    base_pin = commit_fixture(base)
    (base / "base.cpp").write_text("#error ignore working tree\n")
    run([bspm, "publish", "--registry", registry, "--baseline", "--source", "https://example.invalid/base.git",
         "--source-revision", base_pin], cwd=base)
    expect(baseline.read_bytes().endswith(b"package base 1.2.0#0\r\n"), "publish the first baseline pin")
    original = baseline.read_bytes().rstrip() + b"  # keep this"
    baseline.write_bytes(original)

    source = sources / "math"
    (source / "include").mkdir(parents=True)
    (source / "include/math.hpp").write_text("int answer();\n")
    (source / "math.cpp").write_text("#include <base.hpp>\nint answer() { return base() + 2; }\n")
    pin = commit_fixture(source)
    (source / "staged.cpp").write_text("int extra();\n")
    run(["git", "add", "staged.cpp"], cwd=source)
    (source / "math.cpp").write_text("#error ignore unstaged edits\n")
    author = workspace / "publisher"
    author.mkdir()
    manifest = author / "bspm.manifest"
    header = "format 1\npackage math\nversion 2.0.0\n"
    request = "require base >=1.0.0 <2.0.0\n"
    manifest.write_text(header + request)
    recipe = author / "bspm.recipe"
    valid = ("project math\r\ntarget math . --lib -o math \\\r\n"
             "    --source math.cpp --public-include include --depends @base  # keep comment\r\n")
    recipe.write_bytes(valid.encode())
    url = "https://example.invalid/math.git"
    command = [bspm, "publish", author, "--registry", registry, "--source-dir", sources]
    publish = [*command, "--source", url, "--source-revision", pin]
    versions = registry / "packages/math"

    def snapshot() -> dict[Path, bytes | None]:
        return {p: p.read_bytes() if p.is_file() else None for p in registry.rglob("*")}

    baseline.write_bytes(original + b"\r\npackage math 2.0.0#1\r\n")
    run([*publish, "--baseline"], expected=1)
    baseline.write_bytes(original)
    initial = snapshot()
    preview = run([*publish, "--baseline", "--dry-run"]).stdout
    expect("Would publish" in preview and "math 2.0.0#0" in preview and "--depends @base" in preview,
           "preview both the recipe and proposed baseline")
    expect("bspm.package" in preview.splitlines() and "bspm.recipe" in preview.splitlines()
           and "build registry bspm.recipe" in preview, "preview the actual published filenames")
    expect(snapshot() == initial, "preview must preserve registry contents")
    for bad in ([bspm, "publish"], command, [*publish, "--force"], [*publish, "--registry", registry],
                [*publish, "--baseline", "--baseline"], [*publish[:-1], "HEAD"], [*publish[:-1], "0" * 40],
                [*command, "--source", "http://example.invalid/math", "--source-revision", pin],
                [*command, "--source", "https://token@example.invalid/math", "--source-revision", pin]):
        run(bad, expected=1)
    for bad_recipe in (valid.replace("math.cpp", "../math.cpp"), valid.replace("math.cpp", "staged.cpp"),
                       valid.replace("math.cpp", "absent.cpp"), valid.replace("include include", "include absent"),
                       valid.replace("--lib", "--bin"), valid.replace("--lib", "--lib --depends @missing"),
                       valid.replace("--lib", "--lib --depends base::absent"),
                       valid.replace("--lib", "--lib --depends math")):
        recipe.write_bytes(bad_recipe.encode())
        run([*publish, "--baseline"], expected=1)
    recipe.write_bytes(valid.encode())
    for bad_request in ("require missing", "require math", "require base ^3.0.0"):
        manifest.write_text(header + bad_request + "\n")
        run([*publish, "--baseline"], expected=1)
    manifest.write_text(header + request)
    deps = author / "bspm.deps"
    deps.write_text("require base\n")
    run(publish, expected=1)
    deps.unlink()
    stage.mkdir()
    run(publish, expected=1)
    stage.rmdir()
    expect(snapshot() == initial, "failed publishes must preserve the registry")
    (versions / "2.0.0").mkdir(parents=True)
    run(publish, expected=1)
    (versions / "2.0.0").rmdir()
    if os.name != "nt":
        versions.rmdir()
        versions.symlink_to(author, target_is_directory=True)
        run(publish, expected=1)
        expect(not (author / "2.0.0").exists(), "never follow redirected package directories")
        versions.unlink()
    run(publish)
    entry = versions / "2.0.0"
    record = (entry / "bspm.package").read_text()
    expect(baseline.read_bytes() == original, "baseline changes require --baseline")
    expect(f"source git {url}\nsource-revision {pin}\n" in record, "record the pinned Git source")
    expect("require base >=1.0.0 <2.0.0" in record, "preserve direct constraints in registry metadata")
    explicit = valid.encode()
    expect((entry / "bspm.recipe").read_bytes() == explicit, "publish exact target edges and preserve comments")
    expect(recipe.read_bytes() == valid.encode() and not (author / "bspm.lock").exists(), "preserve author files")
    expect(sorted(p.name for p in entry.iterdir()) == ["bspm.package", "bspm.recipe"], "metadata only")
    published = snapshot()
    run([*publish, "--baseline"], expected=1)
    run([*publish, "--dry-run"], expected=1)
    expect(snapshot() == published, "never replace an existing version")


    lock = author / "bspm.lock"
    lock.write_bytes(b"unrelated author lock\n")
    for version in ("2.1.0", "2.2.0"):
        manifest.write_text(header.replace("2.0.0", version) + "require base ^1.0.0\n")
        if version == "2.1.0" and os.name == "nt":
            baseline.chmod(stat.S_IREAD)
            try:
                failure = run([*publish, "--baseline"], expected=1)
                expect("cannot update baseline" in failure.stdout, "reach replacement after moving the entry")
                expect(snapshot() == published, "roll back the version if baseline replacement fails")
            finally:
                baseline.chmod(stat.S_IWRITE)
        run([*publish, "--baseline"])
        line = "math 2.1.0#0" if version == "2.1.0" else "math\t2.2.0#0  # note"
        expected = original + f"\r\npackage {line}\r\n".encode()
        expect(baseline.read_bytes() == expected, "append and replace pins without reformatting")
        expect((versions / version / "bspm.recipe").read_bytes() == explicit, "preserve explicit recipe edges")
        if version == "2.1.0":
            baseline.write_bytes(expected.replace(b"math ", b"math\t").replace(b"#0\r\n", b"#0  # note\r\n"))
    expect(lock.read_bytes() == b"unrelated author lock\n" and not stage.exists(), "leave no author or staging writes")
    expect("staged.cpp" in run(["git", "diff", "--cached", "--name-only"], cwd=source).stdout, "preserve Git index")

    if level == "core":
        return
    commit_fixture(registry)
    # Exercise validation of the published URLs entirely against the scratch Git repositories.
    env = {**os.environ, "GIT_ALLOW_PROTOCOL": "file", "GIT_TERMINAL_PROMPT": "0", "GIT_CONFIG_COUNT": "2"}
    for i, name in enumerate(("base", "math")):
        env[f"GIT_CONFIG_KEY_{i}"] = f"url.{(sources / name).as_uri()}.insteadOf"
        env[f"GIT_CONFIG_VALUE_{i}"] = f"https://example.invalid/{name}.git"
    scratch = workspace / "validation scratch"
    scratch.mkdir()
    env.update({key: str(scratch) for key in ("TEMP", "TMP", "TMPDIR")})
    run([bspm, "package", "validate", entry], env=env)
    run([bspm, "registry", "validate", registry], env=env)
    expect(not list(scratch.glob("bspm-validation-*")), "remove validation clones including read-only Git objects")
    app = workspace / "published consumer"
    app.mkdir()
    (app / "bspm.manifest").write_text("format 1\npackage app\nversion 0.1.0\nrequire math 2.0.0#0\n")
    (app / "main.cpp").write_text('#include <cstdio>\n#include <math.hpp>\nint main() { std::printf("%d\\n", answer()); }\n')
    run([bspm, "install", app, "--registry", registry, "--offline", "--source-dir", sources,
         "-c", toolchain.bspm_selector], env=env)
    run(build_command(bspm, toolchain, app, "--locked", "--offline"), env=env)
    expect(run([bspm, "run", app]).stdout.strip() == "42", "install and run the published dependency chain")
    expect(not run(["git", "status", "--porcelain"], cwd=registry).stdout, "validation and install preserve registry")


def assert_package_registry_validation(bspm: Path, workspace: Path) -> None:
    create_registry_package_fixture(workspace, suffix="-validation")
    registry = workspace / "test-registry-validation"
    source = workspace / "answer-package-source-validation"
    package = registry / "packages" / "answer" / "1.0.0"
    metadata_path = package / "bspm.package"

    for path, old_name in ((registry / "bspm.registry", "registry.bspm"),
                           (registry / "bspm.baseline", "baseline.bspm"),
                           (metadata_path, "package.bspm")):
        old = path.rename(path.with_name(old_name))
        run([bspm, "registry", "validate", registry], expected=1)
        old.rename(path)
    record = metadata_path.read_bytes()
    old = (package / "bspm.recipe").rename(package / "build.bspm")
    metadata_path.write_bytes(record.replace(b"bspm.recipe", b"build.bspm"))
    result = run([bspm, "package", "validate", package], expected=1)
    expect("bspm.recipe" in result.stdout, "reject even an explicitly named old registry recipe")
    metadata_path.write_bytes(record)
    recipe = old.rename(package / "bspm.recipe")
    original_recipe = recipe.read_bytes()
    recipe.write_text("target answer . --source --lib\n")
    result = run([bspm, "package", "validate", package], expected=1)
    expect("--source" in result.stdout and "bspm.recipe" in result.stdout,
           "identify the recipe that contains the empty source list")
    recipe.write_bytes(original_recipe)

    package_result = run([bspm, "package", "validate", package])
    expect(
        "validated package 'answer 1.0.0#0'" in package_result.stdout,
        "package validate should accept a complete registry-owned recipe",
    )

    (source / "bspm.build").write_text((package / "bspm.recipe").read_text())
    run(["git", "add", "bspm.build"], cwd=source)
    run(["git", "commit", "-m", "Add source-owned package recipe"], cwd=source)
    source_revision = run(["git", "rev-parse", "HEAD"], cwd=source).stdout.strip()
    metadata_lines = metadata_path.read_text().splitlines()
    metadata_path.write_text(
        "\n".join(
            f"source-revision {source_revision}"
            if line.startswith("source-revision ")
            else "build source bspm.build"
            if line == "build registry bspm.recipe"
            else line
            for line in metadata_lines
        )
        + "\n"
    )

    source_package_result = run([bspm, "package", "validate", metadata_path])
    expect(
        "validated package 'answer 1.0.0#0'" in source_package_result.stdout,
        "package validate should load a build recipe from the pinned source revision",
    )

    registry_result = run([bspm, "registry", "validate", registry])
    expect(
        "1 packages, 1 versions" in registry_result.stdout,
        "registry validate should report the validated package and version counts",
    )

    invalid_baseline = workspace / "invalid-baseline-registry"
    shutil.copytree(registry, invalid_baseline, ignore=shutil.ignore_patterns(".git"))
    (invalid_baseline / "bspm.baseline").write_text("package answer 2.0.0#0\n")
    baseline_result = run([bspm, "registry", "validate", invalid_baseline], expected=1)
    expect(
        "does not reference an available package version" in baseline_result.stdout,
        "registry validate should reject unavailable baseline references",
    )

    invalid_export = workspace / "invalid-export-registry"
    shutil.copytree(registry, invalid_export, ignore=shutil.ignore_patterns(".git"))
    invalid_metadata = invalid_export / "packages" / "answer" / "1.0.0" / "bspm.package"
    invalid_metadata.write_text(invalid_metadata.read_text().replace("export-target answer", "export-target missing"))
    export_result = run([bspm, "package", "validate", invalid_metadata], expected=1)
    expect(
        "export target 'missing' is not defined" in export_result.stdout,
        "package validate should reject exports missing from the build recipe",
    )

    invalid_dependency = workspace / "invalid-dependency-registry"
    shutil.copytree(registry, invalid_dependency, ignore=shutil.ignore_patterns(".git"))
    dependency_metadata = invalid_dependency / "packages" / "answer" / "1.0.0" / "bspm.package"
    dependency_metadata.write_text(dependency_metadata.read_text() + "require unavailable ^1.0.0\n")
    dependency_result = run([bspm, "registry", "validate", invalid_dependency], expected=1)
    expect(
        "package is not present in the registry" in dependency_result.stdout,
        "registry validate should reject unavailable package dependencies",
    )

    cyclic_dependency = workspace / "cyclic-dependency-registry"
    shutil.copytree(registry, cyclic_dependency, ignore=shutil.ignore_patterns(".git"))
    cyclic_metadata = cyclic_dependency / "packages" / "answer" / "1.0.0" / "bspm.package"
    cyclic_metadata.write_text(cyclic_metadata.read_text() + "require answer 1.0.0#0\n")
    cycle_result = run([bspm, "registry", "validate", cyclic_dependency], expected=1)
    expect(
        "cyclic package dependency involving 'answer'" in cycle_result.stdout,
        "registry validate should reject package dependency cycles",
    )


def assert_clang_header_units(bspm: Path, workspace: Path, toolchain: Toolchain, level: Level) -> None:
    for header in ("cstdio", "detail/message header.hpp"):
        fixture = copy_fixture("header-unit", workspace, suffix=f"-{Path(header).stem}")
        if header != "cstdio":
            custom = fixture / "include" / header
            custom.parent.mkdir(parents=True)
            custom.write_text('inline const char* message() { return "header-unit: ok"; }\n')
            (fixture / "main.cpp").write_text(
                f'import <{header}>;\n#include <cstdio>\nint main() {{ std::puts(message()); }}\n'
            )
        options = ["--include", "include"] if header != "cstdio" else []
        build = build_command(bspm, toolchain, fixture, *options, "-v")
        planned = run([*build, "--dry-run"]).stdout
        pcm = f".cache/{header}.pcm"
        reference = f"-fmodule-file={pcm}"
        expect(reference in planned, f"Clang must import {pcm} in the dry run")
        run([bspm, "compile-commands", fixture, "-c", toolchain.bspm_selector, *options])
        entries = json.loads((fixture / "compile_commands.json").read_text())
        expect(reference in entries[0]["command"], f"compiler database must reference {pcm}")
        if level == "core":
            continue

        run(build)
        artifact = fixture / "build" / toolchain.profile / pcm
        expect(artifact.is_file(), f"Clang must write {pcm}")
        expect(run([bspm, "run", fixture]).stdout.strip() == "header-unit: ok", f"run the {header} importer")
        expect("command:" not in run(build).stdout, f"reuse the unchanged {header} unit and importer")
        artifact.unlink()
        rebuilt = run(build)
        expect(artifact.is_file() and "up to date: main.cpp" not in rebuilt.stdout,
               f"restore the missing {header} unit and rebuild its importer")


def assert_gcc_header_unit_incremental_build(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    fixture = copy_fixture("header-unit", workspace)
    run(build_command(bspm, toolchain, fixture))

    incremental_result = run(build_command(bspm, toolchain, fixture, "-v"))
    expect(
        "up to date: header unit <cstdio>" in incremental_result.stdout,
        "unchanged GCC header units should be reused",
    )
    expect(
        "-xc++-system-header" not in incremental_result.stdout,
        "an unchanged GCC header unit should not invoke the compiler",
    )

    changed_result = run(
        build_command(bspm, toolchain, fixture, "--define", "BSPM_HEADER_UNIT_MODE=1", "-v")
    )
    expect(
        "up to date: header unit <cstdio>" not in changed_result.stdout,
        "changed GCC header-unit compile options should rebuild the artifact",
    )
    expect(
        "-xc++-system-header" in changed_result.stdout,
        "a stale GCC header unit should invoke the compiler",
    )

    changed_incremental_result = run(
        build_command(bspm, toolchain, fixture, "--define", "BSPM_HEADER_UNIT_MODE=1", "-v")
    )
    expect(
        "up to date: header unit <cstdio>" in changed_incremental_result.stdout,
        "the rebuilt GCC header unit should be reused",
    )

    result = run([bspm, "run", fixture])
    expect(result.stdout.strip() == "header-unit: ok", "the GCC header-unit binary should run")
    main = fixture / "main.cpp"
    main.write_text(main.read_text().replace("import <cstdio>;", "#include <cstdio>"))
    run(build_command(bspm, toolchain, fixture))
    cache = fixture / "build" / toolchain.profile / "gcm.cache"
    expect(not list(cache.rglob("cstdio.gcm")), "drop cached header units when imports become includes")


def assert_nested_module_binary(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    fixture = copy_fixture("nested-module", workspace)
    run(build_command(bspm, toolchain, fixture))
    result = run([bspm, "run", fixture])
    expect(result.stdout.strip() == "nested-module: 42", "nested module binary should run")


def assert_release_module_example(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    # GCC 15.2 on Ubuntu hit an internal compiler error only with optimization enabled.
    example = workspace / "module-dependencies"
    shutil.copytree(ROOT / "examples/module-dependencies", example, ignore=shutil.ignore_patterns("build"))
    build = build_command(bspm, toolchain, example, "--release", "-j", "2", "-v")
    run(build)
    output = run([bspm, "run", example]).stdout.strip()
    # The example adds a platform-specific rand() value to the result.
    expect(float(output) >= 644, output)
    expect("command:" not in run(build).stdout, "reuse optimized named modules and header units")


def assert_parallel_build(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    fixture = copy_fixture("multi-source", workspace)
    run(build_command(bspm, toolchain, fixture, "-j", "2"))
    result = run([bspm, "run", fixture])
    expect(result.stdout.strip() == "multi-source: 7", "parallel multi-source binary should run")

    module_fixture = copy_fixture("parallel-modules", workspace)
    run(build_command(bspm, toolchain, module_fixture, "-j", "2"))
    again = run(build_command(bspm, toolchain, module_fixture, "-j", "1", "-v"))
    expect("command:" not in again.stdout, "independent parallel modules should be reusable in a serial build")
    alpha = module_fixture / "alpha.cppm"
    alpha.write_text(alpha.read_text().replace("20", "21"))
    changed = run(build_command(bspm, toolchain, module_fixture, "-j", "2", "-v"))
    expect("up to date: beta.cppm" in changed.stdout and "up to date: main.cpp" not in changed.stdout,
           "recompile transitive importers and reuse the independent provider")
    module_result = run([bspm, "run", module_fixture])
    expect(module_result.stdout.strip() == "parallel-modules: 43", "parallel module levels should build and run")
    if toolchain.name == "gcc":
        alpha.unlink()
        missing = run(build_command(bspm, toolchain, module_fixture), expected=1)
        expect("provider is missing" in missing.stdout, "a stale GCM must not supply a removed module")


def assert_c_sources(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    fixture = workspace / "mixed sources"
    (fixture / "include").mkdir(parents=True)
    header = fixture / "include/value.h"
    header.write_text("#define VALUE 40\n")
    (fixture / "part.c").write_text(
        "#if defined(__cplusplus) || __STDC_VERSION__ < 201710L\n#error expected C17\n#endif\n"
        "#if 0\nimport :not_a_partition;\n#endif\n"
        "#include <value.h>\nint answer(void) { return VALUE + OFFSET; }\n"
    )
    (fixture / "part.cpp").write_text(
        '#include <cstdio>\nextern "C" int answer(void);\n'
        'int main() { std::printf("%d\\n", answer()); }\n'
    )
    args = [fixture, "-c", toolchain.bspm_selector, "--include", "include", "--define", "OFFSET=2"]
    graph = run([bspm, "graph", *args]).stdout
    expect("part.c [C]" in graph and "not_a_partition" not in graph, graph)
    run([bspm, "compile-commands", *args])
    entries = {Path(e["file"]).name: e for e in json.loads((fixture / "compile_commands.json").read_text())}
    c = entries["part.c"]["command"]
    cpp = entries["part.cpp"]["command"]
    expect(entries["part.c"]["output"] != entries["part.cpp"]["output"], "preserve .c and .cpp suffixes")
    expect("std:c++" in cpp or "std=c++" in cpp, cpp)
    expect(all(flag not in c for flag in ("std:c++", "std=c++", "-fmodules", "/EHsc", "/TP")), c)
    if toolchain.name == "msvc":
        expect("/TC" in c and "/std:c17" in c and "/sourceDependencies" in c, c)
    else:
        driver = "gcc" if toolchain.name == "gcc" else "clang"
        expect(c.startswith(driver + " ") and "-std=c17" in c and "-MF" in c, c)
    build = [bspm, "build", *args, "-j", "2", "-v"]
    expect(c in run([*build, "--dry-run"]).stdout, "dry run should match C compiler database")
    expect(c in run(build).stdout, "actual C command should match compiler database")
    expect(run([bspm, "run", fixture]).stdout.strip() == "42", "C++ calls the C function")
    expect("command:" not in run(build).stdout, "mixed build should be current")
    header.write_text("#define VALUE 100\n")
    out = run(build).stdout
    expect("up to date: part.cpp" in out and c in out, "only the C source needs recompilation")
    expect(run([bspm, "run", fixture]).stdout.strip() == "102", "relink changed C object")


def assert_object_paths(bspm: Path, workspace: Path, toolchain: Toolchain, level: Level) -> None:
    for jobs in ("1", "2"):
        fixture = copy_fixture("multi-source", workspace, suffix=f"-object-paths-{jobs}")
        (fixture / "main.cpp").rename(fixture / "part.cpp")
        (fixture / "value.cpp").rename(fixture / "part.cc")
        run([bspm, "compile-commands", fixture, "-c", toolchain.bspm_selector])
        entries = json.loads((fixture / "compile_commands.json").read_text())
        objects = {Path(e["file"]).name: Path(e["output"]) for e in entries}
        expect(set(objects) == {"part.cc", "part.cpp"} and len(set(objects.values())) == 2,
               "same-stem sources need distinct object paths")
        for entry in entries:
            name = Path(entry["file"]).name + toolchain.object_suffix
            expect(Path(entry["output"]).name == name and name + ".d" in entry["command"],
                   "each object and dependency report must retain the source extension")
        if level == "core":
            return

        if jobs == "2":
            # Simulate a profile left behind by the old compiler plan.
            legacy = fixture / "build" / toolchain.profile / ("part" + toolchain.object_suffix)
            legacy.parent.mkdir(parents=True, exist_ok=True)
            legacy.write_bytes(b"obsolete object")
            Path(str(legacy) + ".d").write_text("obsolete report\n")

        build = build_command(bspm, toolchain, fixture, "-j", jobs, "-v")
        run(build)
        expect(run([bspm, "run", fixture]).stdout.strip() == "multi-source: 7", "link both same-stem sources")
        for obj in objects.values():
            expect(obj.is_file() and Path(str(obj) + ".d").is_file(), "build the planned object and report")

        for edited, other, before, after, expected in (
            ("part.cc", "part.cpp", "return 7", "return 40", "multi-source: 40"),
            ("part.cpp", "part.cc", "value());", "value() + 2);", "multi-source: 42"),
        ):
            source = fixture / edited
            original = source.read_text()
            source.write_text(original.replace(before, after))
            stamp = objects[other].stat().st_mtime_ns
            changed = run(build)
            expect(f"up to date: {edited}" not in changed.stdout and f"up to date: {other}" in changed.stdout
                   and objects[other].stat().st_mtime_ns == stamp, f"only recompile {edited}")
            expect(run([bspm, "run", fixture]).stdout.strip() == expected, f"link the updated {edited}")
        expect("command:" not in run(build).stdout, "unchanged same-stem sources should skip all steps")


def assert_generated_headers(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    for jobs in ("1", "2"):
        fixture = copy_fixture("multi-source", workspace, suffix=f"-generated-{jobs}")
        (fixture / "value.cpp").write_text('#include "config.hpp"\nint value() { return CONFIG_VALUE; }\n')
        profile = Path("build") / toolchain.profile
        include = profile / "generated headers"
        header = fixture / include / "config.hpp"
        header.parent.mkdir(parents=True)
        build = build_command(bspm, toolchain, fixture, "--include", include, "-j", jobs, "-v")

        header.write_text("#define CONFIG_VALUE 1\n")
        run(build)
        expect(run([bspm, "run", fixture]).stdout.strip() == "multi-source: 1", "use the generated header")
        main = fixture / profile / ("main.cpp" + toolchain.object_suffix)
        stamp = main.stat().st_mtime_ns

        header.write_text("#define CONFIG_VALUE 222\n")
        changed = run(build)
        expect("up to date: value.cpp" not in changed.stdout, "recompile the generated header consumer")
        expect("up to date: main.cpp" in changed.stdout and main.stat().st_mtime_ns == stamp,
               "reuse the independent object")
        expect(run([bspm, "run", fixture]).stdout.strip() == "multi-source: 222", "link the updated value")
        expect("command:" not in run(build).stdout, "unchanged generated headers skip compilation and linking")

        header.unlink()
        missing = run(build, expected=1)
        expect("config.hpp" in missing.stdout + missing.stderr, "diagnose a missing generated header")


def assert_option_lists(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    root = workspace / "option lists"
    for folder in ("app/src", "app/private headers", "app/inc", "first/a", "first/b", "second/inc"):
        (root / folder).mkdir(parents=True)
    app = root / "app"
    (app / "inc/x.hpp").write_text("constexpr int x = 10;\n")
    (app / "private headers/y.hpp").write_text("constexpr int y = 20;\n")
    (app / "src/main.cpp").write_text(
        '#include <x.hpp>\n#include <y.hpp>\nint extra();\n'
        "int main() { return x + y + extra() + A + B != 42; }\n"
    )
    (app / "extra file.cpp").write_text("int extra() { return 9; }\n")
    for name in ("src/bad.cpp", "src/ignored.cpp", "unselected.cpp"):
        (app / name).write_text("#error source should be excluded\n")
    groups = [("--source", "src", "extra file.cpp"), ("--exclude", "src/bad.cpp", "src/ignored.cpp"),
              ("--include", "inc", "private headers"), ("--define", "A=1", "B=2")]
    grouped = [arg for group in groups for arg in group]
    repeated = [arg for opt, *values in groups for val in values for arg in (opt, val)]
    run(build_command(bspm, toolchain, app, *grouped))
    run([bspm, "run", app])
    out = run(build_command(bspm, toolchain, app, *repeated, "-v")).stdout
    expect("command:" not in out, "grouped and repeated arguments should have identical build signatures")
    for flag in ("--source", "--exclude", "--include", "--public-include", "--define"):
        result = run([bspm, "build", app, flag, "--dry-run"], expected=1)
        expect(flag in result.stdout and "at least one" in result.stdout, result.stdout)
    result = run([bspm, "build", app, "--source", "src", "--typo"], expected=1)
    expect("Invalid option '--typo'" in result.stdout, "lists must stop before an unknown option")

    config = root / "bspm.build"
    for invalid in ("--depends", "--depends --lib", "--source --depends lib"):
        config.write_text(f"target app app {invalid}\n")
        expect("at least one" in run([bspm, "graph"], cwd=root, expected=1).stdout, invalid)
    (root / "first/a/one.hpp").write_text("constexpr int one = 1;\n")
    (root / "first/b/two.hpp").write_text("constexpr int two = 2;\n")
    (root / "second/inc/three.hpp").write_text("constexpr int three = 3;\n")
    (app / "extra file.cpp").write_text(
        '#include <one.hpp>\n#include <two.hpp>\n#include <three.hpp>\n'
        "int extra() { return one + two + three + C; }\n"
    )
    config.write_text(
        "default demo\ncommon --define A=1 B=2\n"
        "target first first --header-only --public-include a b\n"
        "target second second --header-only --public-include inc\n"
        'target demo app --source src \\\n    "extra file.cpp" --source src/main.cpp \\\n'
        '    --exclude src/bad.cpp src/ignored.cpp --include inc "private headers" \\\n'
        "    --depends first second --define C=3\n"
    )
    run(build_command(bspm, toolchain), cwd=root)
    run([bspm, "run"], cwd=root)


def assert_user_build_options(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    fixture = copy_fixture("user-options", workspace)
    options = [
        "--source",
        ".",
        "--exclude",
        "ignored",
        "--include",
        "include",
        "--define",
        "BSPM_DEFINE_VALUE=12",
        "--cxxflag",
        "-DBSPM_CXXFLAG_VALUE=30",
    ]
    run(build_command(bspm, toolchain, fixture, *options))
    result = run([bspm, "run", fixture])
    expect(result.stdout.strip() == "user-options: 42", "user build options should affect compile and discovery")

    depfile = fixture / "build" / toolchain.profile / f"main.cpp{toolchain.object_suffix}.d"
    expect(depfile.is_file(), "each compiler should write a source dependency file")
    if toolchain.name == "msvc":
        expect("config.hpp" in depfile.read_text(encoding="utf-8-sig"), "MSVC report should include project headers")
    incremental_result = run(build_command(bspm, toolchain, fixture, *options, "-v"))
    expect("up to date: main.cpp" in incremental_result.stdout, "unchanged build should skip main")

    header = fixture / "include" / "config.hpp"
    header.write_text(header.read_text().replace(" + ", " - "))
    header_result = run(build_command(bspm, toolchain, fixture, *options, "-v"))
    expect("up to date: main.cpp" not in header_result.stdout, "same-size header edit should rebuild the source")
    result = run([bspm, "run", fixture])
    expect(result.stdout.strip() == "user-options: -18", "header edit should reach the executable")
    depfile.unlink()
    run(build_command(bspm, toolchain, fixture, *options))
    expect(depfile.is_file(), "missing dependency report should be regenerated")
    depfile.write_text("invalid dependency report\n")
    run(build_command(bspm, toolchain, fixture, *options))
    expect("config.hpp" in depfile.read_text(), "replace an unreadable report")
    state = depfile.parent / ".bspm-state"
    state.write_text("bspm-state-v1\n")
    rebuilt = run(build_command(bspm, toolchain, fixture, *options, "-v"))
    expect("command:" in rebuilt.stdout and state.read_text().startswith("bspm-state-v2\n"),
           "rebuild and replace an older state schema")
    saved = header.read_text()
    header.write_text("#error intentional failure\n")
    run(build_command(bspm, toolchain, fixture, *options), expected=1)
    expect(not state.exists(), "failed compile should invalidate previous state")
    header.write_text(saved)
    run(build_command(bspm, toolchain, fixture, *options))
    expect(state.is_file(), "a successful retry should publish fresh state")


def assert_platform_linking(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    if os.name != "nt" and not sys.platform.startswith("linux"):
        return
    project = workspace / "platform libraries"
    for folder in ("core", "bridge", "app"):
        (project / folder).mkdir(parents=True)
    active, other = ("windows", "linux") if os.name == "nt" else ("linux", "windows")
    library, alternate = ("user32", "winmm") if os.name == "nt" else ("dl", "rt")
    config = project / "bspm.build"
    (project / "core/value.c").write_text(
        "#if !defined(FIRST) || LOCAL_VALUE != 42 || defined(WRONG_PLATFORM)\n#error incorrect platform\n#endif\n"
        "int value(void) { return LOCAL_VALUE; }\n"
    )
    (project / "bridge/bridge.cpp").write_text(
        '#ifdef LOCAL_VALUE\n#error leaked definition\n#endif\nextern "C" int value();\n'
        "int bridge() { return value(); }\n"
    )
    (project / "app/main.cpp").write_text("int bridge(); int main() { return bridge() != 42; }\n")
    for invalid in ("--public-link-lib unknown foo", "--public-link-lib windows", "--public-link-lib windows foo.lib",
                    f"--public-link-lib {other} good ../bad", "--platform-define linux", f"--platform-define {other} OK 7BAD"):
        config.write_text(f"target core core --lib {invalid}\n")
        expect("Error:" in run([bspm, "graph"], cwd=project, expected=1).stdout, invalid)

    def write_project(lib: str, inactive: str) -> None:
        config.write_text(
            "default app\n"
            f"target core core --lib -o core --platform-define {active} FIRST LOCAL_VALUE=42 "
            f"--platform-define {other} WRONG_PLATFORM --public-link-lib {other} {inactive} "
            f"--public-link-lib {active} {lib} {lib} --public-link-lib {active} {lib}\n"
            "target bridge bridge --lib -o bridge --depends core\n"
            "target app app --depends bridge\n"
        )

    def link_arg(name: str) -> str:
        return name + ".lib" if toolchain.name == "msvc" else "-l" + name

    build = build_command(bspm, toolchain, "-v")
    write_project(library, "missing_library")
    plan = run([*build, "--dry-run"], cwd=project).stdout
    expect("missing_library" not in plan and "WRONG_PLATFORM" not in plan, plan)
    expect(plan.count(link_arg(library)) == 1 and link_arg(library) in plan.splitlines()[-1], plan)
    out = run(build, cwd=project).stdout
    lines = [line for line in out.splitlines() if line.startswith("command: ")]
    expect(sum(line.count(link_arg(library)) for line in lines) == 1 and link_arg(library) in lines[-1], out)
    run([bspm, "run"], cwd=project)
    write_project(library, "other_missing_library")
    expect("command:" not in run(build, cwd=project).stdout, "inactive libraries must not trigger a relink")
    write_project(alternate, "other_missing_library")
    changed = run(build, cwd=project).stdout
    expect(changed.count("command: ") == 1 and link_arg(alternate) in changed, changed)


def assert_public_flags(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    project = workspace / "public flags"
    for name in ("api", "adapter", "app"):
        (project / name).mkdir(parents=True)
    link = "/DBSPM_LINK" if toolchain.name == "msvc" else "-DBSPM_LINK"
    config = project / "bspm.build"
    config.write_text(
        "project flags\ndefault app\n"
        "target api api --lib -o api --compile-flag -DPRIVATE_API --link-flag INVALID_PRIVATE_LINK "
        f"--public-compile-flag -DAPI_LEVEL=1 --public-link-flag {link}=1\n"
        "target adapter adapter --lib -o adapter --depends api --public-compile-flag -DADAPTER\n"
        "target app app --bin -o app --depends adapter --depends api\n"
    )
    (project / "api/api.cpp").write_text(
        "#if !defined(PRIVATE_API) || defined(ADAPTER)\n#error bad flag scope\n#endif\n"
        "int api() { return API_LEVEL; }\n"
    )
    obsolete = project / "api/obsolete.cpp"
    obsolete.write_text("int obsolete() { return 0; }\n")
    guard = "#if defined(PRIVATE_API) || !defined(ADAPTER)\n#error bad flag scope\n#endif\n"
    (project / "adapter/adapter.cpp").write_text(guard + "int api(); int adapter() { return api() - API_LEVEL; }\n")
    (project / "app/main.cpp").write_text(guard + "int adapter(); int main() { return adapter() + API_LEVEL - 1; }\n")

    def commands(*options: str) -> list[str]:
        output = run(build_command(bspm, toolchain, project, "--project", "-v", *options)).stdout
        return sorted(line.removeprefix("command: ") for line in output.splitlines() if line.startswith("command: "))

    planned = commands("--dry-run", "-j", "2")
    run([bspm, "compile-commands", project, "--project", "-c", toolchain.bspm_selector])
    database = json.loads((project / "compile_commands.json").read_text())
    expect(len(database) == 4, "one compile command per source")
    for entry in database:
        command = entry["command"]
        expect(command in planned and command.count("-DAPI_LEVEL=1") == 1, "consistent public flags across the diamond")
        expect(link not in command, "link flags must stay off compiler invocations")
    expect(sum(link in command for command in planned) == 1, "only the final link uses public linker flags")
    expect(all("INVALID_PRIVATE_LINK" not in command for command in planned), "archive no private linker flags")
    expect(commands("-j", "2") == planned, "verbose parallel build should execute the planned commands")
    run([bspm, "run"], cwd=project)
    tracked = [path for path in project.rglob("*") if path.is_file() and "build" in path.parts]
    timestamps = {path: path.stat().st_mtime_ns for path in tracked}
    expect(not commands("-j", "1"), "serial build should reuse parallel results")
    expect(all(path.stat().st_mtime_ns == stamp for path, stamp in timestamps.items()),
           "a no-op should preserve outputs and state")
    config.write_text(config.read_text().replace("BSPM_LINK=1", "BSPM_LINK=2"))
    changed = commands()
    expect(len(changed) == 1 and link + "=2" in changed[0], "public link changes should only relink the consumer")
    config.write_text(config.read_text().replace("API_LEVEL=1", "API_LEVEL=2"))
    expect(sum("-DAPI_LEVEL=2" in command for command in commands("-j", "2")) == 4,
           "public compile change should rebuild provider and consumers")
    obsolete.unlink()
    changed = commands()
    expect(len(changed) == 2 and all("-DAPI_LEVEL" not in command for command in changed),
           "removing a source should only rebuild its archive and relink")
    archive = project / "api/build" / toolchain.profile / static_library_name_for(toolchain.name, "api")
    members = run(["lib", "/list", archive] if toolchain.name == "msvc" else ["ar", "t", archive]).stdout
    expect("obsolete" not in members and "api.cpp" + toolchain.object_suffix in members,
           "archive should contain only current objects")
    expect(not commands("-j", "2"), "unchanged parallel build should run no commands")


def assert_library_outputs(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    static_fixture = copy_fixture("static-library", workspace)
    run(build_command(bspm, toolchain, static_fixture, "--lib", "-o", "math"))
    static_output = static_fixture / "build" / toolchain.profile / toolchain.static_library_name
    expect(
        static_output.is_file(),
        f"static library smoke build should create {toolchain.static_library_name}",
    )

    shared_fixture = copy_fixture("shared-library", workspace)
    run(build_command(bspm, toolchain, shared_fixture, "--shared", "-o", "greeting"))
    shared_output = shared_fixture / "build" / toolchain.profile / toolchain.shared_library_name
    expect(
        shared_output.is_file(),
        f"shared library smoke build should create {toolchain.shared_library_name}",
    )


def assert_shared_target_paths(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    project = workspace / "shared paths"
    source = project / "lib/src"
    source.mkdir(parents=True)
    (project / "helper.cpp").write_text("int helper() { return 42; }\n")
    (project / "bspm.build").write_text(
        f"common -c {toolchain.bspm_selector} --source ../../helper.cpp\n"
        "target Demo lib/src --lib -o helper\n"
        "target demo lib/src --lib -o helper\n"
    )
    run([bspm, "compile-commands", "all"], cwd=project)
    entries = json.loads((project / "compile_commands.json").read_text())
    profiles = {Path(e["directory"]).resolve() for e in entries}
    expect(len(profiles) == 2, "case-sensitive target names need distinct profile paths on every host")
    for entry in entries:
        profile = Path(entry["directory"]).resolve()
        expect(profile in Path(entry["output"]).resolve().parents, "external source objects stay inside each profile")
    graph = run([bspm, "graph", "all"], cwd=project)
    planned = {Path(line[7:]).resolve() for line in graph.stdout.splitlines() if line.startswith("build: ")}
    expect(planned == profiles, "graph and compiler database agree on target directories")
    rejected = run([bspm, "build", "demo", "-o", "../outside", "--dry-run"], cwd=project, expected=1)
    expect("must stay in its build directory" in rejected.stdout, "shared targets cannot escape their profiles")


def assert_run_target_selection(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    project = workspace / "run targets"
    app = project / "app"
    app.mkdir(parents=True)
    for name in ("first", "second"):
        (app / f"{name}.cpp").write_text(f'#include <cstdio>\nint main() {{ std::puts("{name}"); }}\n')
    (project / "bspm.build").write_text(
        "project demo\ndefault second\n"
        "target first app --bin --source first.cpp -o first\n"
        "target second app --bin --source second.cpp -o second\n"
    )

    run(build_command(bspm, toolchain, "first"), cwd=project)
    for args in (["second", "-v"], []):
        missing = run([bspm, "run", *args], cwd=project, expected=1)
        expect("bspm build second" in missing.stdout, "suggest building the missing target")
        expect("first" not in missing.stdout.splitlines() and "command:" not in missing.stdout,
               "a missing target must never launch the other executable")

    # A tool with the right filename in a different directory is still the wrong program.
    run([bspm, "compile-commands", "all", "-c", toolchain.bspm_selector], cwd=project)
    entries = json.loads((project / "compile_commands.json").read_text())
    profiles = {Path(entry["file"]).stem: Path(entry["directory"]) for entry in entries}
    tools = profiles["second"] / "tools"
    tools.mkdir(parents=True)
    suffix = toolchain.executable_suffix
    shutil.copy2(profiles["first"] / f"first{suffix}", tools / f"second{suffix}")
    missing = run([bspm, "run", "second"], cwd=project, expected=1)
    expect("bspm build second" in missing.stdout, "match the full output path within each profile")

    run(build_command(bspm, toolchain, "all", "--release"), cwd=project)
    for args, name in ((["first"], "first"), (["second"], "second"), ([], "second")):
        result = run([bspm, "run", *args], cwd=project)
        expect(result.stdout.strip() == name, f"run the requested program {name}")

    run([bspm, "clean", "first"], cwd=project)
    run([bspm, "run", "first"], cwd=project, expected=1)
    expect(run([bspm, "run"], cwd=project).stdout.strip() == "second", "clean only first across profiles")
    run([bspm, "clean", "all"], cwd=project)
    expect(not (app / "build").exists(), "clean all should remove both targets' profiles")

    folder = copy_fixture("simple-bin", workspace, suffix="-custom-output")
    run(build_command(bspm, toolchain, folder, "--output", "bin/custom"))
    result = run([bspm, "run", folder])
    expect(result.stdout.strip() == "simple-bin: ok", "preserve folder output overrides")


def assert_shared_source_targets(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    project = workspace / "shared sources"
    app = project / "app"
    app.mkdir(parents=True)
    (app / "main.cpp").write_text(
        '#include <cstdio>\nint main() { std::puts(WHICH == 1 ? "first" : "second"); }\n'
    )
    (project / "bspm.build").write_text(
        f"project demo\ndefault second\ncommon -c {toolchain.bspm_selector}\n"
        "target first app --bin --define WHICH=1\n"
        "target second ./app/. --bin --define WHICH=2\n"
    )
    for order in (("first", "second"), ("second", "first")):
        for name in order:
            run([bspm, "build", name], cwd=project)
        for name in order:
            result = run([bspm, "run", name], cwd=project)
            expect(result.stdout.strip() == name, f"{name} keeps its own default executable after building {order}")
        run([bspm, "clean", "all"], cwd=project)

    run([bspm, "build", "all"], cwd=project)
    run([bspm, "compile-commands", "all"], cwd=project)
    entries = json.loads((project / "compile_commands.json").read_text())
    expect(len(entries) == 2, "each target compiles the same source once")
    objects = {Path(entry["output"]).resolve() for entry in entries}
    profiles = {Path(entry["directory"]).resolve() for entry in entries}
    expect(len(objects) == 2 and all(path.is_file() for path in objects), "distinct real objects for one source")
    expect(len(profiles) == 2 and all((path / ".bspm-state").is_file() for path in profiles),
           "each target has its own incremental state")
    unchanged = run([bspm, "build", "all", "-v"], cwd=project)
    expect("command:" not in unchanged.stdout, "unchanged siblings should skip compiling and linking")

    second = next(Path(e["directory"]) for e in entries if "WHICH=2" in e["command"])
    stamps = {p: p.stat().st_mtime_ns for p in second.rglob("*") if p.is_file()}
    run([bspm, "build", "first", "--define", "EXTRA=1"], cwd=project)
    expect(all(p.stat().st_mtime_ns == stamp for p, stamp in stamps.items()), "rebuild leaves sibling files intact")
    run([bspm, "clean", "first"], cwd=project)
    expect(run([bspm, "run"], cwd=project).stdout.strip() == "second", "default target survives sibling cleanup")
    run([bspm, "run", "first"], cwd=project, expected=1)
    run([bspm, "clean", "all"], cwd=project)
    expect(not (app / "build").exists(), "clean all removes the last shared build directory")


def assert_project_build_run_and_clean(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    fixture = copy_fixture("project-config", workspace)
    run(build_command(bspm, toolchain, fixture, "--project"))

    math_output = fixture / "libs" / "math" / "build" / toolchain.profile / toolchain.static_library_name
    greeting_output = fixture / "libs" / "greeting" / "build" / toolchain.profile / toolchain.shared_library_name
    app_output = fixture / "app" / "build" / toolchain.profile / toolchain.app_name

    expect(math_output.is_file(), "project build should create the static dependency")
    expect(greeting_output.is_file(), "project build should create the shared dependency")
    expect(app_output.is_file(), "project build should create the app executable")

    runtime_env = None
    if os.name != "nt":
        runtime_env = os.environ.copy()
        loader_path_name = "DYLD_LIBRARY_PATH" if sys.platform == "darwin" else "LD_LIBRARY_PATH"
        existing_loader_path = runtime_env.get(loader_path_name)
        runtime_env[loader_path_name] = (
            str(app_output.parent)
            if not existing_loader_path
            else f"{app_output.parent}{os.pathsep}{existing_loader_path}"
        )

    result = run([bspm, "run"], cwd=fixture, env=runtime_env)
    expect(result.stdout.strip() == "project-config: 42", "configured project should run")

    run([bspm, "clean", "all"], cwd=fixture)
    expect(not (fixture / "libs" / "math" / "build").exists(), "clean all should remove math build dir")
    expect(
        not (fixture / "libs" / "greeting" / "build").exists(),
        "clean all should remove greeting build dir",
    )
    expect(not (fixture / "app" / "build").exists(), "clean all should remove app build dir")


def assert_package_modules(bspm: Path, workspace: Path, toolchain: Toolchain, level: Level) -> None:
    registry = workspace / "module-registry"
    registry.mkdir()
    (registry / "bspm.registry").write_text("registry modules\nformat 1\n")
    baseline = registry / "bspm.baseline"

    def publish_basis(version: str, seed: int) -> None:
        source = workspace / "basis-source"
        source.mkdir(exist_ok=True)
        (source / "basis.cppm").write_text(
            f"export module demo.basis;\nexport constexpr int seed() {{ return {seed}; }}\n"
        )
        write_semver_registry_package(registry, source, commit_fixture(source), "basis", version, [])
        (registry / f"packages/basis/{version}/bspm.recipe").write_text(
            "target core . --lib -o basis --source basis.cppm\n"
        )
        baseline.write_text(f"package basis {version}#0\npackage calc 1.0.0#0\n")
        commit_fixture(registry)

    calc = workspace / "calc-source"
    calc.mkdir()
    (calc / "calc.cppm").write_text(
        "export module demo.calc;\nexport import demo.basis;\nexport int total() { return seed() + 2; }\n"
    )
    write_semver_registry_package(registry, calc, commit_fixture(calc), "calc", "1.0.0", [("basis", "^1.0.0")])
    (registry / "packages/calc/1.0.0/bspm.recipe").write_text(
        "target core . --lib -o calc --source calc.cppm --depends @basis\n"
    )
    publish_basis("1.0.0", 40)

    project = workspace / "module-app"
    (project / "app").mkdir(parents=True)
    (project / "other").mkdir()
    (project / "other/other.cpp").write_text("int main() {}\n")
    (project / "app/main.cpp").write_text(
        'import demo.calc;\n#include <cstdio>\nint main() { std::printf("%d %d\\n", seed(), total()); }\n'
    )
    (project / "bspm.manifest").write_text(
        f'format 1\npackage demo\nversion 0.1.0\nregistry "{registry.as_uri()}"\nrequire calc\n'
    )
    (project / "bspm.build").write_text(
        "default app\ntarget app app --depends @calc\ntarget other other -o unrelated\n"
    )
    run([bspm, "install"], cwd=project)
    flags = ["--locked", "--offline", "-c", toolchain.bspm_selector]
    graph = run([bspm, "graph", "app", *flags], cwd=project).stdout
    expect("target order: basis::core calc::core app" in graph, graph)
    expect("module imports: demo.basis" in graph and "module imports: demo.calc" in graph, graph)
    consumer = graph.partition("target: app\n")[2]
    expect("module provider: demo.basis from basis::core" in consumer, graph)
    expect("module provider: demo.calc from calc::core" in consumer, graph)
    expect("module provider:" not in run([bspm, "graph", "other", *flags], cwd=project).stdout,
           "an independent target must not inherit package modules")

    # A local interface must not overwrite a transitive provider in GCC's shared module cache.
    duplicate = project / "app/duplicate.cppm"
    duplicate.write_text("export module demo.basis;\n")
    for cmd in (["graph"], ["build", "--dry-run"], ["compile-commands"]):
        error = run([bspm, *cmd, *flags], cwd=project, expected=1).stdout
        expect("defines module 'demo.basis' already provided by a dependency" in error, error)
    duplicate.unlink()
    if level == "core":
        return

    lock = project / "bspm.lock"
    original = lock.read_bytes()
    run([bspm, "install", "--prebuild", *flags], cwd=project)
    expect(lock.read_bytes() == original, "prebuilding both packages must preserve the lock")
    build = [bspm, "build", "all", "-v", "-j", "2", *flags]

    def check_build(version: str, expected: str) -> str:
        pinned = lock.read_bytes()
        expect(f"package basis {version}#0 " in pinned.decode(), "check the transitive provider pin")
        output = run(build, cwd=project).stdout
        expect(run([bspm, "run", "app"], cwd=project).stdout.strip() == expected, output)
        expect("command:" not in run(build, cwd=project).stdout, "unchanged module graph should be reusable")
        expect(lock.read_bytes() == pinned, "offline module builds must preserve the lock")
        return output

    check_build("1.0.0", "40 42")
    publish_basis("1.1.0", 41)
    run([bspm, "update", "calc"], cwd=project)
    changed = check_build("1.1.0", "41 43")
    expect("up to date: other.cpp" in changed and "up to date: unrelated" in changed, changed)
    expect("up to date: main.cpp" not in changed, changed)


def assert_transitive_library_build(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    registry = workspace / "library-registry"
    registry.mkdir()
    (registry / "bspm.registry").write_text("registry libraries\nformat 1\n")
    (registry / "bspm.baseline").write_text("package api 1.0.0#0\npackage base 1.0.0#0\n")
    for name, body in (("base", "return 40;"), ("api", "return base() + 2;")):
        source = workspace / f"{name}-source"
        (source / "src").mkdir(parents=True)
        (source / "include").mkdir()
        (source / "include" / f"{name}.hpp").write_text(f"int {name}();\n")
        (source / "src" / "package.cpp").write_text(f"#include <base.hpp>\nint {name}() {{ {body} }}\n")
        write_semver_registry_package(registry, source, commit_fixture(source), name, "1.0.0", [])
    api = registry / "packages" / "api" / "1.0.0" / "bspm.package"
    api.write_text(api.read_text() + "dependency base >=1.0.0,<2.0.0\n")
    commit_fixture(registry)

    app = workspace / "library-consumer"
    app.mkdir()
    (app / "main.cpp").write_text('#include <api.hpp>\n#include <cstdio>\nint main() { std::printf("%d\\n", api()); }\n')
    manifest = app / "bspm.manifest"
    header = "format 1\npackage consumer\nversion 0.1.0\n"
    manifest.write_text(header + "require api\n")
    graph = run([bspm, "resolve", app, "--registry", registry]).stdout
    expect("dependency base 1.0.0#0" in graph, "legacy recipe should select the transitive package")
    configured = header + "registry ../library-registry\nrequire api\n"
    manifest.write_text(configured)
    resolve = [bspm, "resolve", "-C", app]
    expect(run(resolve).stdout == graph, "both registry selections should select the same two libraries")
    lock = app / "bspm.lock"
    expect(not lock.exists() and not (app / ".bspm").exists(), "metadata resolution must not install")
    run([bspm, "install", "-C", app])
    saved = lock.read_bytes()
    expect(run(resolve).stdout == graph and lock.read_bytes() == saved, "inspect a Git lock without rewriting")
    run(build_command(bspm, toolchain, app, "--locked"))
    expect(run([bspm, "run", app]).stdout.strip() == "42", "legacy dependency supplies headers and static link inputs")
    expect(manifest.read_text() == configured, "keep identity metadata untouched")
    (registry / "bspm.baseline").write_text("package api 1.0.0#0\n")
    commit_fixture(registry)
    expect("registry revision" in run(resolve, expected=1).stdout, "do not silently inspect another revision")
    expect(lock.read_bytes() == saved, "read-only registry mismatch must preserve existing pins")


def assert_import_library_repair(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    if os.name != "nt" or toolchain.name not in ("clang", "msvc"):
        return
    registry = workspace / "dll-registry"
    registry.mkdir()
    (registry / "bspm.registry").write_text("registry dlls\nformat 1\n")
    (registry / "bspm.baseline").write_text("package answer 1.0.0#0\n")
    source = workspace / "dll-source"
    source.mkdir()
    (source / "value.cpp").write_text("__declspec(dllexport) int value() { return 42; }\n")
    write_semver_registry_package(registry, source, commit_fixture(source), "answer", "1.0.0", [])
    (registry / "packages/answer/1.0.0/bspm.recipe").write_text(
        "target core . --shared -o answer --source value.cpp\n")
    app = workspace / "dll-consumer"
    app.mkdir()
    (app / "bspm.manifest").write_text("format 1\npackage demo\nversion 0.1.0\nrequire answer\n")
    (app / "main.cpp").write_text("__declspec(dllimport) int value();\nint main() { return value() != 42; }\n")
    install = [bspm, "install", app, "--offline", "--prebuild", "-c", toolchain.bspm_selector]
    build = build_command(bspm, toolchain, app, "--locked", "--offline")
    run([*install, "--registry", registry])
    library, = (app / ".bspm").rglob("answer.lib")
    for damage in ("missing", "corrupt"):
        if damage == "missing":
            library.unlink()
        else:
            library.write_bytes(b"broken")
        result = run(build, expected=1)
        expect("damaged package installation" in result.stdout, "reject a damaged import library before linking")
        run([*install, "--locked"])
        expect(library.is_file() and library.read_bytes() != b"broken", "repair the import library")
        run(build)
        run([bspm, "run", app])
    warm = run([*install, "--locked"])
    expect("Using installed packages" in warm.stdout, "reuse a complete DLL and import library")


def assert_offline_install(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    registry = workspace / "offline registry"
    registry.mkdir()
    (registry / "bspm.registry").write_text("registry offline\nformat 1\n")
    (registry / "bspm.baseline").write_text("package left 1.0.0#0\npackage right 1.0.0#0\n")
    mirrors = workspace / "local mirrors"
    # left uses the header but only right references base's symbol. Linking left, base, right fails.
    for name, body in (("base", "return 40;"), ("left", "return offset;"), ("right", "return base();")):
        source = mirrors / name
        (source / "src").mkdir(parents=True)
        (source / "include").mkdir()
        header = f"int {name}();\n" + ("constexpr int offset = 2;\n" if name == "base" else "")
        (source / "include" / f"{name}.hpp").write_text(header)
        unit = source / "src/package.cpp"
        unit.write_text(f"#include <base.hpp>\nint {name}() {{ {body} }}\n")
        run(["git", "init", "-q"], cwd=source)
        run(["git", "add", "."], cwd=source)
        run(["git", "-c", "user.name=Fixture", "-c", "user.email=test@example.invalid",
             "commit", "--no-gpg-sign", "-qm", "Commit package"], cwd=source)
        pin = run(["git", "rev-parse", "HEAD"], cwd=source).stdout.strip()
        unit.write_text("#error staged changes must not be exported\n")
        run(["git", "add", "."], cwd=source)
        unit.write_text("#error uncommitted changes must not be exported\n")
        write_semver_registry_package(registry, source, pin, name, "1.0.0", [])
        record = registry / "packages" / name / "1.0.0/bspm.package"
        record.write_text(record.read_text().replace(source.as_posix(), f"https://example.invalid/{name}.git")
                          + ("dependency base 1.0.0\n" if name != "base" else ""))

    base_recipe = registry / "packages/base/1.0.0/bspm.recipe"
    base_recipe.write_text(base_recipe.read_text().rstrip() + " --public-compile-flag -DBASE_API=42\n")
    app = workspace / "offline app"
    app.mkdir()
    manifest = app / "bspm.manifest"
    manifest.write_text("format 1\npackage demo\nversion 0.1.0\nrequire left\nrequire right\n")
    (app / "main.cpp").write_text(
        '#include <left.hpp>\n#include <right.hpp>\n#include <cstdio>\nstatic_assert(BASE_API == 42);\n'
        'int main() { std::printf("%d\\n", left() + right()); }\n'
    )
    env = {**os.environ, "GIT_ALLOW_PROTOCOL": "", "GIT_TERMINAL_PROMPT": "0"}
    lock = app / "bspm.lock"
    cache = app / ".bspm"
    install = [bspm, "install", app, "--offline", "--prebuild", "-c", toolchain.bspm_selector]
    local = [*install, "--registry", registry, "--source-dir", mirrors]
    run([*local, "--locked"], expected=1, env=env)
    miss = run([*install, "--registry", registry], expected=1, env=env)
    expect("offline" in miss.stdout and "fetch package" not in miss.stdout, "no network fallback on cache miss")
    record = registry / "packages/base/1.0.0/bspm.package"
    saved = record.read_bytes()
    record.write_text("\n".join("source-revision " + "0" * 40 if line.startswith("source-revision ") else line
                                for line in record.read_text().splitlines()) + "\n")
    run(local, expected=1, env=env)
    record.write_bytes(saved)
    expect(not lock.exists() and not list(cache.rglob("installed.bspm")), "missing commits must not publish state")
    recipe = registry / "packages/base/1.0.0/bspm.recipe"
    valid_recipe = recipe.read_bytes()
    recipe.write_bytes(valid_recipe.replace(b"src/package.cpp", b"src/missing.cpp"))
    run(local, expected=1, env=env)
    expect(not lock.exists() and not list(cache.rglob("installed.bspm")), "failed prebuild must not publish state")
    recipe.write_bytes(valid_recipe)
    run(local, env=env)
    pinned = lock.read_bytes()
    expect(pinned.startswith(b"format 2\nregistry offline local\n"), "snapshot install creates a format 2 lock")
    expect("uncommitted" in (mirrors / "base/src/package.cpp").read_text(), "retain local Git changes")
    expect("staged" in run(["git", "show", ":src/package.cpp"], cwd=mirrors / "base").stdout, "retain the index")
    archive, = cache.rglob(static_library_name_for(toolchain.name, "base"))
    modified = archive.stat().st_mtime_ns
    recipe.write_text(recipe.read_text() + "# drift\n")
    run([*local, "--locked"], expected=1, env=env)
    registry.rename(workspace / "unavailable registry")
    mirrors.rename(workspace / "unavailable mirrors")
    warm = run([*install, "--locked"], env=env)
    expect("Using installed packages" in warm.stdout, "warm offline install should verify the completed profile")
    build = build_command(bspm, toolchain, app, "--offline", "--locked")
    run(build, env=env)
    expect(run([bspm, "run", app]).stdout.strip() == "42", "shared static provider must link after both consumers")
    expect(archive.stat().st_mtime_ns == modified, "warm installs and consumer builds reuse the prebuilt archive")
    run([*build, "--release"], env=env)
    expect(len(list(cache.rglob(static_library_name_for(toolchain.name, "base")))) == 2,
           "build a missing release profile on demand without rebuilding debug")
    run([*install, "--locked", "--release"], env=env)
    run([*build, "--release"], env=env)
    run([bspm, "clean", app])
    expect(archive.is_file(), "clean should preserve installed profiles")
    (app / "app").mkdir()
    (app / "main.cpp").rename(app / "app/main.cpp")
    (app / "bspm.build").write_text("project demo\ntarget app app --bin -o demo --depends @left --depends @right\n")
    run([*build, "--project"], env=env)
    expect(run([bspm, "run"], cwd=app).stdout.strip() == "42", "configured targets select their own dependencies")
    receipt = archive.parent.parent / "installed.bspm"
    config = app / "bspm.build"
    original = config.read_bytes()
    config.write_text(f"project demo\ndefault app\ncommon -c {toolchain.bspm_selector} --debug\n"
                      "target app app --bin -o demo --release --depends @left --depends @right\n"
                      "target other app --bin -o other --depends @left --depends @right\n")
    run([bspm, "build", "all", "--offline", "--source", "main.cpp", "--bin"], cwd=app, env=env)
    run([bspm, "compile-commands", "all", "--offline", "--source", "main.cpp", "--bin"], cwd=app, env=env)
    database = (app / "compile_commands.json").read_text()
    for mode in ("debug", "release"):
        expect(f"{toolchain.name}-{mode}-" in database, f"include {mode} package commands")
    receipt.write_text("format 99\n")
    config.write_text(config.read_text() + "target independent app --bin -o independent\n")
    graph = run([bspm, "graph", "independent", "--offline"], cwd=app, env=env)
    expect("left::" not in graph.stdout, "an unrelated target ignores an unused damaged prebuild")
    for command in ("build", "graph", "compile-commands"):
        run([bspm, command, app, "--project", "--offline"], env=env)
        run([bspm, command, app, "--project", "--offline", "--debug"], expected=1, env=env)
    expect(run([bspm, "run"], cwd=app).stdout.strip() == "42", "target selects release without CLI overrides")
    config.write_bytes(original)
    archive.write_bytes(b"broken archive")
    run([*build, "--project"], expected=1, env=env)
    run([*install, "--locked"], env=env)
    expect(archive.read_bytes() != b"broken archive", "rebuild damaged package outputs on explicit reinstall")
    run([*build, "--project"], env=env)
    next(archive.parents[3].glob("inputs/src/**/base.hpp")).write_text("#error edited cache\n")
    run([*build, "--project"], expected=1, env=env)
    expect(lock.read_bytes() == pinned, "cache validation must not rewrite the lock")


def assert_header_only_package(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    app = create_registry_package_fixture(workspace, suffix="-headers")
    registry = workspace / "test-registry-headers"
    package = registry / "packages/answer/1.0.0"
    recipe = package / "bspm.recipe"
    for options, hint in (("", "--public-include"), ("--public-include missing", "missing"),
                          ("--public-include ..", "invalid --header-only"),
                          ("--public-include include --lib", "--header-only"),
                          ("--public-include include -o unused", "--header-only"),
                          ("--public-include include --source src", "--source")):
        recipe.write_text(f"target answer . --header-only {options}\n")
        failure = run([bspm, "package", "validate", package], expected=1)
        expect(hint in failure.stdout, f"reject invalid header-only options: {options}")

    # The fixture's source tree also contains a module. It must never be discovered.
    link = "/DHEADER_LINK" if toolchain.name == "msvc" else "-DHEADER_LINK"
    recipe.write_text("target answer . --header-only --public-include include "
                      f"--public-compile-flag -DANSWER=42 --public-link-flag {link}\n")
    run(["git", "commit", "-am", "Export only the answer headers"], cwd=registry)
    # Validation can start under an alias such as RUNNER~1 on Windows CI.
    scratch = workspace / "validation temp"
    scratch.mkdir()
    if os.name == "nt":
        import ctypes
        alias = ctypes.create_unicode_buffer(32768)
        size = ctypes.windll.kernel32.GetShortPathNameW(str(scratch), alias, len(alias))
        temp = alias.value if 0 < size < len(alias) else str(scratch)
    else:
        link_path = workspace / "validation-alias"
        link_path.symlink_to(scratch, target_is_directory=True)
        temp = str(link_path)
    run([bspm, "registry", "validate", registry], env={**os.environ, "TEMP": temp, "TMP": temp, "TMPDIR": temp})
    (app / "api").mkdir()
    (app / "api/api.hpp").write_text('#include <answer.hpp>\nconstexpr int value() { return ANSWER + answer_offset(); }\n')
    (app / "api/ignored.cpp").write_text("#error header-only source discovery\n")
    (app / "app/main.cpp").write_text('#include <api.hpp>\nint main() { return value() != 42; }\n')
    (app / "bspm.build").write_text(
        "default app\n"
        "target api api --header-only --public-include . --depends @answer\n"
        "target app app --bin --depends api\n"
        "target api-tests app --test --depends api\n"
    )
    run([bspm, "install"], cwd=app)
    lock = (app / "bspm.lock").read_bytes()
    options = ["--locked", "--offline", "-c", toolchain.bspm_selector]
    install = [bspm, "install", "--prebuild", *options]
    run(install, cwd=app)
    expect("Using installed packages" in run(install, cwd=app).stdout, "reuse header-only prebuild receipt")
    graph = run([bspm, "graph", *options], cwd=app).stdout
    expect(graph.count("type: header-only") == 2 and "answer.cppm" not in graph, "skip header-only sources")
    plan = run([bspm, "build", "--dry-run", *options], cwd=app).stdout
    expect(plan.count(link) == 1, "propagate the public link flag once to the final link")
    run([bspm, "compile-commands", *options], cwd=app)
    entries = json.loads((app / "compile_commands.json").read_text())
    expect(len(entries) == 1 and "-DANSWER=42" in entries[0]["command"], "export flags transitively")
    run([bspm, "build", *options], cwd=app)
    run([bspm, "run"], cwd=app)
    suite = run([bspm, "test", "-C", app, *options]).stdout
    expect("[pass] api-tests" in suite and "1 passed, 0 failed" in suite, suite)
    expect(not (app / "api/build").exists(), "a local header-only target needs no build directory")
    cache = app / ".bspm/v1"
    outputs = [p for p in cache.rglob("*") if p.is_file() and "out" in p.relative_to(cache).parts]
    expect([p.name for p in outputs] == ["installed.bspm"], "a header-only package produces only its receipt")
    expect((app / "bspm.lock").read_bytes() == lock, "the offline build must preserve the lock")
    run([bspm, "run", "api"], cwd=app, expected=1)
    run([bspm, "clean", "api"], cwd=app)
    run([bspm, "run"], cwd=app)

    # A package with no translation units must also pass the local publisher's checks.
    author = workspace / "headers-publisher"
    (author / "include").mkdir(parents=True)
    (author / "include/config.hpp").write_text("#pragma once\n")
    (author / "bspm.manifest").write_text("format 1\npackage config\nversion 1.0.0\n")
    (author / "bspm.recipe").write_text("target config . --header-only --public-include include\n")
    pin = commit_fixture(author)
    run([bspm, "publish", "--dry-run", "--registry", registry, "--source", "https://example.invalid/config.git",
         "--source-revision", pin], cwd=author)


def assert_registry_package_build(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    fixture = create_registry_package_fixture(workspace)
    install_result = run([bspm, "install", "-C", fixture])
    expect("installed dependencies" in install_result.stdout, "install should resolve dependencies before a build")
    expect((fixture / "bspm.lock").is_file(), "install should create bspm.lock when it is missing")
    cache = fixture / ".bspm"
    archive_name = static_library_name_for(toolchain.name, "answer")
    expect(not list(cache.rglob(archive_name)), "install defaults to source restore")
    (fixture / "other").mkdir()
    (fixture / "other/main.cpp").write_text("int main() { return 0; }\n")
    config = fixture / "bspm.build"
    config.write_text(config.read_text() + "\ntarget other other --bin -o other\n")
    run([bspm, "install", "-C", fixture, "--offline", "--locked", "--prebuild", "-c", toolchain.bspm_selector])
    expect(len(list(cache.rglob(archive_name))) == 1, "prebuild only the requested exported module target")
    graph = run([bspm, "graph", "other", "--offline"], cwd=fixture)
    expect("answer::" not in graph.stdout and "answer.cppm" not in graph.stdout, "keep configured scope per target")
    run([bspm, "compile-commands", "other", "--offline", "-c", toolchain.bspm_selector], cwd=fixture)
    expect("answer" not in (fixture / "compile_commands.json").read_text(), "unrelated targets inherit no package flags")
    run(build_command(bspm, toolchain, fixture, "--project"))
    incremental_result = run(build_command(bspm, toolchain, fixture, "--project", "-v"))
    expect(
        "up to date: src/answer.cppm" in incremental_result.stdout,
        "cached package sources should build incrementally",
    )
    result = run([bspm, "run"], cwd=fixture)
    expect(result.stdout.strip() == "package-consumer: 42", "registry package should build, link, and run")

    implicit_fixture = create_implicit_registry_package_fixture(workspace, suffix="-implicit")
    run([bspm, "add", "answer"], cwd=implicit_fixture)
    run([bspm, "build", "-c", toolchain.bspm_selector], cwd=implicit_fixture)
    implicit_incremental = run([bspm, "build", "-v", "-c", toolchain.bspm_selector], cwd=implicit_fixture)
    expect(
        "up to date: src/answer.cppm" in implicit_incremental.stdout,
        "simple package sources should build incrementally",
    )
    implicit_result = run([bspm, "run"], cwd=implicit_fixture)
    expect(
        implicit_result.stdout.strip() == "package-consumer: 42",
        "a simple project should import, link, and run its package default target",
    )


def assert_fmt_consumer(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    project = workspace / "registry-package"
    shutil.copytree(ROOT / "examples" / "registry-package", project,
                    ignore=shutil.ignore_patterns(".bspm", "build"))
    lock = project / "bspm.lock"
    pinned = lock.read_bytes()
    run([bspm, "install", "--locked"], cwd=project)
    expect(lock.read_bytes() == pinned, "install changed the example lockfile")
    run(build_command(bspm, toolchain, "--locked", "--offline"), cwd=project)
    executable = project / "app" / "build" / toolchain.profile / ("registry-package" + toolchain.executable_suffix)
    expect(executable.is_file(), f"expected the consumer in {toolchain.profile}")
    result = run([bspm, "run"], cwd=project)
    expect(result.stdout.splitlines() == ["registry-package: 42"], f"unexpected fmt output: {result.stdout!r}")
    expect(lock.read_bytes() == pinned, "building or running the example changed its lockfile")
    print(f"{toolchain.profile} consumer passed with unchanged lockfile: {result.stdout.strip()}")


def assert_test_report(bspm: Path, workspace: Path, toolchain: Toolchain) -> None:
    project = workspace / "test-report"
    shutil.copytree(ROOT / "examples/test-report", project, ignore=shutil.ignore_patterns(".bspm", "build"))
    lock = project / "bspm.lock"
    pinned = lock.read_bytes()
    run([bspm, "install", "--locked"], cwd=project)
    expect(lock.read_bytes() == pinned, "install changed the test-report lockfile")

    # No Git transport is allowed after the single online restore.
    env = {**os.environ, "GIT_ALLOW_PROTOCOL": "", "GIT_TERMINAL_PROMPT": "0"}
    flags = ["--locked", "--offline", "-c", toolchain.bspm_selector, "-j", "2", "-v"]
    build = [bspm, "build", *flags]
    tests = [bspm, "test", *flags]
    expected = ["checkout: 3 passed, 0 failed, 1 slow, 42 ms total", "  SLOW  place order (25 ms)"]
    for repeat in (False, True):
        output = run(build, cwd=project, env=env).stdout
        result = run([bspm, "run"], cwd=project, env=env).stdout
        expect(result.splitlines() == expected, f"unexpected test-report output: {result!r}")
        suite = run(tests, cwd=project, env=env).stdout
        for line in ("[pass] stats-tests", "[pass] report-tests", "2 passed, 0 failed"):
            expect(line in suite.splitlines(), suite)
        if repeat:
            expect("command:" not in output, f"unchanged app rebuilt:\n{output}")
            # Verbose test runs also print the commands that launch the test executables.
            expect("command:" not in suite.partition("[run]")[0], f"unchanged tests rebuilt:\n{suite}")
        expect(lock.read_bytes() == pinned, "offline build or tests changed the test-report lockfile")

    # A stale module importer would still accept a duration equal to the threshold.
    provider = project / "stats/stats.cppm"
    original = provider.read_text()
    expect("ms >= slow_ms" in original, "expected the inclusive threshold in report.stats")
    provider.write_text(original.replace("ms >= slow_ms", "ms > slow_ms"))
    failed = run(tests, cwd=project, env=env, expected=1).stdout
    expect("[fail] stats-tests" in failed and "[fail] report-tests" in failed and "0 passed, 2 failed" in failed, failed)
    provider.write_text(original)
    recovered = run(tests, cwd=project, env=env).stdout
    expect("2 passed, 0 failed" in recovered, recovered)
    expect(lock.read_bytes() == pinned, "module edits changed the test-report lockfile")
    print(f"{toolchain.profile} test-report passed: offline run, tests, incremental reuse and module invalidation")


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Run bspm smoke coverage.")
    parser.add_argument("--toolchain", choices=("gcc", "clang", "msvc"), default="gcc")
    parser.add_argument("--level", choices=("core", "full"), default="full")
    parser.add_argument("--fmt-consumer", action="store_true",
                        help="fetch the locked registry and fmt sources, then build and run the configured example")
    parser.add_argument("--test-report", action="store_true",
                        help="restore the locked test-report example, then run and test it offline")
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    toolchain = create_toolchain(args.toolchain)
    level: Level = args.level

    with tempfile.TemporaryDirectory(prefix="bspm-smoke-") as temporary:
        workspace = Path(temporary)
        bspm = build_bspm(workspace, toolchain)

        assert_cli_basics(bspm, toolchain)
        assert_compiler_diagnostics(bspm, workspace, toolchain)
        assert_test_runner(bspm, workspace, toolchain)
        if toolchain.name == "msvc":
            assert_msvc_charset(bspm, workspace)
        assert_generated_project_scaffolds(bspm, workspace, toolchain)
        assert_package_input_protection(bspm, workspace)
        assert_manifest_resolution(bspm, workspace)
        assert_lock_migration(bspm, workspace)
        assert_git_lock_migration(bspm, workspace, toolchain)
        assert_dry_run_plans(bspm, workspace, toolchain)
        if toolchain.name == "clang":
            assert_clang_header_units(bspm, workspace, toolchain, level)
        assert_shared_target_paths(bspm, workspace, toolchain)
        assert_c_sources(bspm, workspace, toolchain)
        assert_option_lists(bspm, workspace, toolchain)
        assert_platform_linking(bspm, workspace, toolchain)
        assert_package_modules(bspm, workspace, toolchain, level)
        assert_object_paths(bspm, workspace, toolchain, level)
        assert_semantic_version_resolution(bspm, workspace)
        assert_package_registry_validation(bspm, workspace)
        assert_header_only_package(bspm, workspace, toolchain)
        assert_recipe_revision(bspm, workspace, toolchain)
        assert_package_publish(bspm, workspace, toolchain, level)

        if args.fmt_consumer:
            assert_fmt_consumer(bspm, workspace, toolchain)
        if args.test_report:
            assert_test_report(bspm, workspace, toolchain)

        if level == "full":
            assert_simple_binary(bspm, workspace, toolchain)
            if toolchain.name == "gcc":
                assert_gcc_header_unit_incremental_build(bspm, workspace, toolchain)
            assert_nested_module_binary(bspm, workspace, toolchain)
            assert_release_module_example(bspm, workspace, toolchain)
            assert_parallel_build(bspm, workspace, toolchain)
            assert_generated_headers(bspm, workspace, toolchain)
            assert_user_build_options(bspm, workspace, toolchain)
            assert_public_flags(bspm, workspace, toolchain)
            assert_library_outputs(bspm, workspace, toolchain)
            assert_run_target_selection(bspm, workspace, toolchain)
            assert_shared_source_targets(bspm, workspace, toolchain)
            assert_project_build_run_and_clean(bspm, workspace, toolchain)
            assert_registry_package_build(bspm, workspace, toolchain)
            assert_transitive_library_build(bspm, workspace, toolchain)
            assert_offline_install(bspm, workspace, toolchain)
            assert_import_library_repair(bspm, workspace, toolchain)

    print(f"{toolchain.name} {level} smoke tests passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
