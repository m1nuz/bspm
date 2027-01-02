"""Package or test a native BSPM release archive. Run from the BSPM checkout."""

from __future__ import annotations

import argparse
import hashlib
import os
from pathlib import Path
import platform
import re
import shutil
import sys
import tarfile
import tempfile
import zipfile

from smoke import ROOT, assert_generated_project_scaffolds, create_toolchain, expect, run


WINDOWS = sys.platform == "win32"
EXE = "bspm.exe" if WINDOWS else "bspm"
SUFFIX = "windows-x86_64.zip" if WINDOWS else "linux-x86_64.tar.gz"
LICENSE = ROOT / "LICENSE"


def release_version() -> str:
    changelog = (ROOT / "CHANGELOG.md").read_text(encoding="utf-8")
    version = re.search(r"^## \[([0-9]+\.[0-9]+\.[0-9]+)\]", changelog, re.MULTILINE)
    if not version:
        raise ValueError("No numbered release in CHANGELOG.md")
    expected = version.group(1)
    if os.environ.get("GITHUB_REF_TYPE") == "tag" or os.environ.get("GITHUB_EVENT_NAME") == "release":
        tag = os.environ["GITHUB_REF_NAME"]
        expect(tag == expected, f"tag {tag} does not match CHANGELOG.md version {expected}")
    return expected


def check_version(exe: Path, version: str) -> None:
    actual = run([exe, "version"]).stdout.strip()
    expect(actual == f"bspm {version}", f"expected bspm {version}, got {actual!r}")


def checksum(archive: Path) -> bytes:
    digest = hashlib.sha256(archive.read_bytes()).hexdigest()
    return f"{digest}  {archive.name}\n".encode("ascii")


def pack(archive: Path, version: str) -> None:
    exe = ROOT / "build" / EXE
    check_version(exe, version)
    archive.parent.mkdir(parents=True, exist_ok=True)
    if WINDOWS:
        with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as output:
            output.write(exe, EXE)
            output.write(LICENSE, "LICENSE")
    else:
        with tarfile.open(archive, "w:gz") as output:
            output.add(exe, EXE)
            output.add(LICENSE, "LICENSE")
    archive.with_name(archive.name + ".sha256").write_bytes(checksum(archive))
    print(f"Packaged {archive.name}")


def verify(archive: Path, version: str) -> None:
    expected = archive.with_name(archive.name + ".sha256").read_bytes()
    expect(checksum(archive) == expected, f"checksum mismatch for {archive.name}")
    with tempfile.TemporaryDirectory(prefix="bspm-release-") as tmp:
        workspace = Path(tmp)
        install = workspace / "installed cli"
        if WINDOWS:
            with zipfile.ZipFile(archive) as package:
                package.extractall(install)
        else:
            with tarfile.open(archive) as package:
                package.extractall(install, filter="data")
        expect({p.name for p in install.iterdir()} == {EXE, "LICENSE"}, "unexpected archive contents")
        expect((install / "LICENSE").read_bytes() == LICENSE.read_bytes(), "incorrect license")
        os.environ["PATH"] = str(install) + os.pathsep + os.environ["PATH"]
        exe = Path(shutil.which("bspm") or "")
        expect(exe == install / EXE, "downloaded BSPM must be executable on PATH")
        check_version(exe, version)
        toolchain = create_toolchain("msvc" if WINDOWS else "gcc")
        print(run([exe, "doctor", "-c", toolchain.bspm_selector], cwd=workspace).stdout)
        assert_generated_project_scaffolds(exe, workspace, toolchain)
        print(f"Verified {archive.name} and both quick starts")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=("pack", "verify"))
    args = parser.parse_args()
    if sys.platform not in ("win32", "linux") or platform.machine().lower() not in ("x86_64", "amd64"):
        parser.error("release builds require x86-64 Windows or Linux")
    version = release_version()
    archive = ROOT / "build" / "dist" / f"bspm-{version}-{SUFFIX}"
    if args.command == "pack":
        pack(archive, version)
    else:
        verify(archive, version)
