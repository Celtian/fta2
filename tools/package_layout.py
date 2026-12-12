"""Validate the member paths and platform layout of FTA2 package archives."""

import posixpath
import re
from pathlib import PurePosixPath


LICENSE_FILES = {"LICENSE", "SCUMMVM-COPYRIGHT", "NUKED-LGPL-2.1", "SDL-LICENSE.txt",
                 "SCUMMVM-ICONS-GPL-2.0.txt", "THIRD-PARTY.txt"}
WINDOWS_LICENSE_FILES = {"LIBCXXABI-LICENSE.txt", "LIBUNWIND-LICENSE.txt", "ZIG-LICENSE.txt",
                         "MINGW-COPYING.txt", "LIBCXX-LICENSE.txt"}


def validate_runtime_layout(root, members):
    """Keep the same small player layout across the three desktop platforms."""
    paths = {str(path.relative_to(root)) for info, path in members if not info.is_dir()}
    windows = "bin/fta2-ce.exe" in paths
    mac = root.endswith("Darwin-arm64") or "-Darwin-" in root
    launcher = ("Faery Tale Adventure II.exe" if windows else
                "Faery Tale Adventure II.command" if mac else "Faery Tale Adventure II")
    required = {launcher, "START-HERE.txt", "bin/fta2-ce.exe" if windows else "bin/fta2-ce"}
    required.update("licenses/" + name for name in LICENSE_FILES)
    if windows:
        required.add("bin/SDL3.dll")
    elif not any(path.startswith("lib/") and "SDL3" in path for path in paths):
        raise ValueError("Runtime ZIP is missing the SDL shared library")
    if required - paths:
        raise ValueError("Runtime ZIP is missing player files: " + ", ".join(sorted(required - paths)))
    for info, path in members:
        relative = path.relative_to(root)
        if not relative.parts:
            continue
        folder = relative.parts[0]
        if info.is_dir():
            if (folder not in ("bin", "lib", "licenses") or
                    any(part in ("Headers", "Modules") for part in relative.parts)):
                raise ValueError(f"Unnecessary runtime directory: {relative}")
            continue
        name = str(relative)
        allowed = (name in required or
                   (windows and name in {"licenses/windows-runtime/" + item
                                         for item in WINDOWS_LICENSE_FILES}) or
                   (windows and folder == "bin" and re.fullmatch(
                       r"(?:vcruntime|msvcp|concrt|vcomp)140[\w.]*\.dll", relative.name, re.I)) or
                   (folder == "lib" and (re.fullmatch(r"libSDL3(?:\.so(?:\.[0-9]+)*|(?:\.[0-9]+)*\.dylib)", relative.name) or
                    ("SDL3.framework" in relative.parts and
                     not any(part in ("Headers", "Modules") for part in relative.parts)))))
        if not allowed:
            raise ValueError(f"Unnecessary runtime file: {relative}")


def safe_members(archive, allow_symlinks=False):
    members, seen = [], set()
    for info in archive.infolist():
        path = PurePosixPath(info.filename)
        if (path.is_absolute() or ".." in path.parts or not path.parts
                or "\\" in info.filename or ":" in info.filename):
            raise ValueError(f"Unsafe ZIP entry: {info.filename}")
        key = str(path).casefold()
        if key in seen:
            raise ValueError(f"Duplicate ZIP entry: {info.filename}")
        seen.add(key)
        members.append((info, path))
    roots = {path.parts[0] for _, path in members}
    if len(roots) != 1:
        raise ValueError("ZIP must contain a single package directory")
    root = next(iter(roots))
    for info, path in members:
        if ((info.external_attr >> 16) & 0o170000) == 0o120000:
            if not allow_symlinks:
                raise ValueError(f"Source ZIP contains a symbolic link: {path}")
            target = archive.read(info).decode("utf-8")
            resolved = PurePosixPath(posixpath.normpath(str(path.parent / target)))
            if (PurePosixPath(target).is_absolute() or "\\" in target or ":" in target
                    or not resolved.parts or resolved.parts[0] != root):
                raise ValueError(f"Runtime ZIP contains an unsafe symbolic link: {path}")
    return root, members
