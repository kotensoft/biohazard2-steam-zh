"""Import one confirmed classic Steam JP save into a separate Proton directory.

Use only after closing the game. No source file is changed or moved. This does
not migrate `[]` configuration records, other game editions, or Steam Cloud files.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import stat
import tempfile

NAME = re.compile(r"(?:レオン|クレア)[１２]＿[０-９]{2}＿[^/\\:*?\"<>|\x00-\x1f]{1,70}\.BIOHAZARD2", re.IGNORECASE)
SIZE = 2048


def proton_name(name: str) -> str:
    if NAME.fullmatch(name):
        return name
    try:
        converted = name.encode("cp936").decode("cp932")
        if converted.encode("cp932").decode("cp936") == name and NAME.fullmatch(converted):
            return converted
    except UnicodeError:
        pass
    raise ValueError("unrecognized classic Steam JP save filename")


def checked_directory(directory: Path) -> Path:
    target = directory.absolute()
    if target.resolve(strict=True) != target or not target.is_dir():
        raise ValueError("expected an existing destination directory with no symlinks or path aliases")
    return target


def read_exact(path: Path) -> bytes:
    fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
    with os.fdopen(fd, "rb") as handle:
        info = os.fstat(handle.fileno())
        if not stat.S_ISREG(info.st_mode) or info.st_size != SIZE:
            raise ValueError("expected a regular classic Steam JP save of exactly 2048 bytes")
        data = handle.read(SIZE + 1)
    if len(data) != SIZE or not data.startswith(b"SC"):
        raise ValueError("unexpected classic Steam JP save header")
    return data


def import_save(source: Path, destination: Path, apply: bool = False) -> dict:
    source = source.absolute()
    if source.resolve(strict=True) != source:
        raise ValueError("source must not use a symlink or path alias")
    destination = checked_directory(destination)
    name = proton_name(source.name)
    if destination == source.parent:
        raise ValueError("use a separate Proton save directory")
    target = destination / name
    data = read_exact(source)
    sha = hashlib.sha256(data).hexdigest()
    result = {"file": name, "sha256": sha}
    def compare():
        if read_exact(target) != data:
            raise FileExistsError("this save slot already exists with different data; nothing overwritten")
        return dict(result, status="already-present")
    if target.exists() or target.is_symlink():
        return compare()
    if not apply:
        return dict(result, status="preview")
    with tempfile.NamedTemporaryFile(dir=destination, prefix=".bio2-import-", delete=True) as staged:
        staged.write(data)
        staged.flush()
        os.fsync(staged.fileno())
        try:
            os.link(staged.name, target)
        except FileExistsError:
            return compare()
    return dict(result, status="copied")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("source", type=Path, help="one exported save file")
    p.add_argument("destination", type=Path, help="the separate Proton save folder")
    p.add_argument("--apply", action="store_true", help="copy without replacing a destination; defaults to preview")
    a = p.parse_args()
    try:
        print(json.dumps(import_save(a.source, a.destination, a.apply), ensure_ascii=False))
    except (OSError, ValueError) as e:
        p.exit(2, f"{e}\n")


if __name__ == "__main__":
    main()
