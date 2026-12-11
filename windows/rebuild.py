#!/usr/bin/env python3
"""Rebuild an independent native Windows edition from an unmodified Steam JP copy."""
import argparse
from compression import zstd
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import stat
import struct
import sys
import tempfile

try:
    from adt_codec import decode
except ModuleNotFoundError:
    # Source checkout only. The packaged helper ships the same decoder beside this file.
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "linux"))
    from adt_codec import decode


NATIVE = "game/japanese/d3d9.dll"
MARKER = b"RE2ZH-WINDOWS-V1\n"
DIGEST = re.compile(r"[0-9a-f]{64}\Z")
SEGMENT = re.compile(r"[A-Za-z0-9_. -]+\Z")
RESERVED = re.compile(r"(?:con|prn|aux|nul|com[1-9]|lpt[1-9])\Z", re.I)


def absolute(path):
    return Path(os.path.abspath(path.expanduser()))


def plain(path, directory=False):
    for member in (path, *path.parents):
        meta = member.lstat()
        if (stat.S_ISLNK(meta.st_mode) or
                (getattr(meta, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT)):
            raise ValueError(f"Links and junctions are not supported: {member}")
        if member != path or directory:
            if not stat.S_ISDIR(meta.st_mode):
                raise ValueError(f"Expected directory: {member}")
        elif not stat.S_ISREG(meta.st_mode):
            raise ValueError(f"Expected regular file: {member}")
    return path


def safe_key(key):
    if not isinstance(key, str):
        raise ValueError("Invalid manifest path")
    parts = key.split("/")
    if any(not SEGMENT.fullmatch(p) or p[0] == " " or p[-1] in " ." or
           RESERVED.fullmatch(p.split(".")[0]) for p in parts):
        raise ValueError(f"Invalid manifest path: {key}")
    return Path(*parts)


def checked_keyset(entries):
    result = set()
    for key in entries:
        safe_key(key)
        folded = key.casefold()
        if folded in result:
            raise ValueError(f"Case-insensitive path collision: {key}")
        result.add(folded)


def digest(file):
    with file.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def verified(path, expected):
    if not isinstance(expected, str) or not DIGEST.fullmatch(expected):
        raise ValueError("Invalid SHA-256 in manifest")
    plain(path)
    if digest(path) != expected:
        raise ValueError(f"File version or checksum mismatch: {path.name}")
    return path


def bank(file):
    return atlas_bgra(file.read_bytes())


def atlas_bgra(data):
    values = decode(data)[20:20+256*256*2]
    if len(values) != 256*256*2:
        raise ValueError("Unexpected stock font layout")
    lut = [bytes(((b<<3)|(b>>2), (g<<2)|(g>>4), (r<<3)|(r>>2), 255))
           for v in range(65536) for b,g,r in [((v>>10)&31, ((v>>5)&31)*2, v&31)]]
    return b"".join(lut[v] for v, in struct.iter_unpack("<H", values))


def apply_delta(output, blob, reference):
    limit = 4 * 1024 * 1024
    if not 8 <= len(reference) <= limit or blob.stat().st_size > limit:
        raise ValueError("Unexpected Zstandard patch size")
    prefix = zstd.ZstdDict(reference, is_raw=True).as_prefix
    dec = zstd.ZstdDecompressor(
        zstd_dict=prefix, options={zstd.DecompressionParameter.window_log_max: 22})
    data = dec.decompress(blob.read_bytes(), max_length=limit + 1)
    if len(data) > limit or not dec.eof or dec.unused_data:
        raise ValueError("Invalid or oversized Zstandard patch frame")
    with output.open("xb") as stream:
        stream.write(data)


# The original Steam graphics launcher rewrites this settings-only INI.
# Construct defaults locally for the independent edition; never read, reset,
# or require the user's mutable original graphics settings.
DISPLAY_CONFIG = "japanese/dxcfg.ini"
DISPLAY_DEFAULT = ("\r\n".join(("[dxcfg]", "display=desktop",
    "presentation=application", "aspect=enabled", "scaling=fit",
    "vsync=application", "gamma=1.0", "anisotropic=application",
    "antialiasing=application", ""))).encode("ascii")


def rebuild(stock, base_pack, dest, native, native_sha, check_only=False):
    stock, base_pack, dest, native = map(absolute, (stock, base_pack, dest, native))
    plain(stock, True)
    plain(base_pack, True)
    plain(dest.parent, True)
    if (dest == stock or dest in stock.parents or
            (stock in dest.parents and not (dest.parent == stock and dest.name == "re2zh")) or
            dest == base_pack or base_pack in dest.parents or dest in base_pack.parents or
            dest.exists() or dest.is_symlink() or os.path.lexists(dest)):
        raise ValueError("Destination must be new and must not overlap existing game files")
    verified(native, native_sha)
    manifest = json.loads(plain(base_pack / "manifest.json").read_text(encoding="utf-8"))
    stock_entries, targets, jobs, payloads = (manifest[k] for k in ("stock", "target", "jobs", "pack"))
    for entries in (stock_entries, targets, jobs, payloads):
        checked_keyset(entries)
    forbidden = ("game/japanese/zh-saves/", "game/japanese/re2zh-windows.v1")
    if (NATIVE not in targets or targets[NATIVE] == native_sha or set(jobs)-set(targets)
            or any(not key.startswith("game/japanese/") or key.lower().startswith(forbidden)
                   for key in targets)):
        raise ValueError("Not a supported baseline game-only manifest")
    config_key = "game/" + DISPLAY_CONFIG
    generated = DISPLAY_CONFIG in stock_entries
    if generated:
        canonical = hashlib.sha256(DISPLAY_DEFAULT).hexdigest()
        if (stock_entries[DISPLAY_CONFIG] != canonical or targets.get(config_key) != canonical
                or config_key in jobs
                or any(job.get("source") == DISPLAY_CONFIG for job in jobs.values())):
            raise ValueError("Unexpected independent graphics settings recipe")
    for key, expected in stock_entries.items():
        if not (generated and key == DISPLAY_CONFIG):
            verified(stock / safe_key(key), expected)
    for key, expected in payloads.items():
        verified(base_pack / safe_key(key), expected)
    if check_only:
        return len(targets)

    # Keep all writes on the destination volume. Nothing is published into the
    # chosen path until every reconstructed target has passed its digest check.
    with tempfile.TemporaryDirectory(prefix=".re2zh-stage-", dir=dest.parent) as directory:
        stage = Path(directory)
        refs = {}
        for key, expected in sorted(targets.items()):
            rel = safe_key(key.removeprefix("game/"))
            output = stage / rel
            output.parent.mkdir(parents=True, exist_ok=True)
            job = jobs.get(key)
            if key == NATIVE:
                shutil.copyfile(native, output)
                expected = native_sha
            elif generated and key == config_key:
                output.write_bytes(DISPLAY_DEFAULT)
            elif job is None:
                if stock_entries.get(rel.as_posix()) != expected:
                    raise ValueError(f"Unverified stock copy: {key}")
                shutil.copyfile(stock / rel, output)
            else:
                payload = job["payload"]
                if payload not in payloads:
                    raise ValueError(f"Unverified patch input: {key}")
                blob = base_pack / safe_key(payload)
                kind = job["kind"]
                if kind == "new":
                    shutil.copyfile(blob, output)
                else:
                    name = job["source"]
                    if name not in stock_entries:
                        raise ValueError(f"Unverified patch reference: {key}")
                    ref = stock / safe_key(name)
                    if kind == "atlas":
                        if name not in refs:
                            refs[name] = bank(ref)
                        reference = refs[name]
                    elif kind == "delta":
                        if ref.stat().st_size > 4 * 1024 * 1024:
                            raise ValueError("Unexpected stock reference size")
                        reference = ref.read_bytes()
                    else:
                        raise ValueError("Invalid patch kind")
                    apply_delta(output, blob, reference)
            verified(output, expected)
        jp = stage / "japanese"
        (jp / "re2zh-windows.v1").write_bytes(MARKER)
        (jp / "zh-saves").mkdir()
        dest.mkdir()
        try:
            jp.rename(dest / "japanese")
        except BaseException:
            dest.rmdir()
            raise
    return len(targets)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    for name in ("stock", "base-pack", "dest", "native"):
        p.add_argument("--" + name, type=Path, required=True)
    p.add_argument("--native-sha", required=True)
    p.add_argument("--check-only", action="store_true")
    args = p.parse_args()
    try:
        n = rebuild(args.stock, args.base_pack, args.dest, args.native,
                    args.native_sha, args.check_only)
    except (ValueError, TypeError, OSError, KeyError, zstd.ZstdError) as exc:
        p.exit(1, f"{exc}\n")
    print(f"{n} files: {'input check passed' if args.check_only else 'independent Windows build verified'}")


if __name__ == "__main__":
    main()
