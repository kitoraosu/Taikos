#!/usr/bin/env python3
"""Verify the staged Taikos runtime layout and package it for distribution.

The script is used by the CI workflow on every platform, so it does not rely
on shell specific behaviour: the staging directory is read from the file that
CMake writes during the post-build step, the required content is checked
explicitly and the archive is verified before it is handed over to the upload
step.
"""

from __future__ import annotations

import argparse
import sys
import tarfile
import zipfile
from pathlib import Path

REQUIRED_FILES = (
    "assets/arial.ttf",
    "assets/hitcircle.png",
    "assets/hitcircleover.png",
    "assets/hitsound1.ogg",
    "assets/hitsound2.ogg",
    "Skins/Default/taiko-hitnormal.ogg",
    "Skins/Default/taiko-hitclap.ogg",
    "Skins/Default/taikohitcircle.png",
    "Skins/Default/taikohitcircleoverlay.png",
)

WINDOWS_REDIST = ("msvcp140.dll", "vcruntime140.dll", "vcruntime140_1.dll")

BASS_NAMES = ("bass.dll", "libbass.so", "libbass.dylib")
EXE_NAMES = ("Taikos.exe", "Taikos")


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--stage-dir", help="directory that holds the staged runtime layout")
    group.add_argument("--stage-dir-file", help="file written by CMake that holds the staging directory")
    parser.add_argument("--output", required=True, help="path of the archive that is created")
    parser.add_argument("--format", required=True, choices=("zip", "tar.gz"))
    parser.add_argument("--exe-name", help="name of the executable (auto detected by default)")
    parser.add_argument("--require-songs", action="store_true", help="require a non empty Songs/ directory")
    return parser.parse_args()


def resolve_stage_dir(args: argparse.Namespace) -> Path:
    if args.stage_dir:
        stage_dir = Path(args.stage_dir)
    else:
        stamp = Path(args.stage_dir_file)
        if not stamp.is_file():
            sys.exit(f"error: staging directory file not found: {stamp}")
        stage_dir = Path(stamp.read_text(encoding="utf-8").strip())
    if not stage_dir.is_dir():
        sys.exit(f"error: staging directory not found: {stage_dir}")
    return stage_dir


def find_executable(stage_dir: Path, requested: str | None) -> Path:
    candidates = (requested,) if requested else EXE_NAMES
    for name in candidates:
        candidate = stage_dir / name
        if candidate.is_file() and candidate.stat().st_size > 0:
            return candidate
    sys.exit(f"error: no executable found in {stage_dir} (looked for {', '.join(candidates)})")


def collect_missing(stage_dir: Path, exe: Path, require_songs: bool) -> list[str]:
    missing: list[str] = []

    for relative in REQUIRED_FILES:
        path = stage_dir / relative
        if not path.is_file():
            missing.append(f"runtime resource: {relative}")
        elif path.stat().st_size == 0:
            missing.append(f"runtime resource is empty: {relative}")

    bass = [name for name in BASS_NAMES if (stage_dir / name).is_file()]
    if not bass:
        missing.append("native library: " + " / ".join(BASS_NAMES))

    if exe.suffix.lower() == ".exe":
        for relative in WINDOWS_REDIST:
            if not (stage_dir / relative).is_file():
                missing.append(f"runtime library: {relative}")

    if require_songs:
        songs = stage_dir / "Songs"
        if not songs.is_dir():
            missing.append("song directory: Songs/")
        elif not any(songs.rglob("*")):
            missing.append("song directory is empty: Songs/")

    return missing


def build_zip(stage_dir: Path, output: Path) -> None:
    with zipfile.ZipFile(output, "w", zipfile.ZIP_DEFLATED) as archive:
        for path in sorted(stage_dir.rglob("*")):
            if path.is_file():
                archive.write(path, path.relative_to(stage_dir).as_posix())


def build_tar(stage_dir: Path, output: Path) -> None:
    with tarfile.open(output, "w:gz") as archive:
        for path in sorted(stage_dir.rglob("*")):
            if path.is_file():
                archive.add(path, path.relative_to(stage_dir).as_posix())


def verify_archive(output: Path, fmt: str, exe_name: str) -> list[str]:
    missing: list[str] = []
    if fmt == "zip":
        with zipfile.ZipFile(output) as archive:
            names = set(archive.namelist())
    else:
        with tarfile.open(output) as archive:
            names = {member.name for member in archive.getmembers() if member.isfile()}

    for relative in (exe_name, *REQUIRED_FILES):
        if relative not in names:
            missing.append(relative)
    return missing


def main() -> int:
    args = parse_args()
    stage_dir = resolve_stage_dir(args)
    exe = find_executable(stage_dir, args.exe_name)

    missing = collect_missing(stage_dir, exe, args.require_songs)
    if missing:
        sys.exit("error: the staged runtime layout is incomplete:\n  - " + "\n  - ".join(missing))

    output = Path(args.output)
    if output.parent != Path(""):
        output.parent.mkdir(parents=True, exist_ok=True)
    if args.format == "zip":
        build_zip(stage_dir, output)
    else:
        build_tar(stage_dir, output)

    if not output.is_file() or output.stat().st_size == 0:
        sys.exit(f"error: the archive was not created: {output}")

    missing = verify_archive(output, args.format, exe.name)
    if missing:
        sys.exit("error: the archive is incomplete:\n  - " + "\n  - ".join(missing))

    file_count = sum(1 for path in stage_dir.rglob("*") if path.is_file())
    print(f"packaged {file_count} file(s) from {stage_dir} into {output} ({output.stat().st_size} bytes)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
