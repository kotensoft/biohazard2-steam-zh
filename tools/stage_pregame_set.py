#!/usr/bin/env python3
"""Stage the tested pre-game menu set as stock-relative patch data."""
import argparse
import json
import os
import re
from pathlib import Path
import subprocess

from stage_pregame_delta import plain, sha

CONTRACT = Path(__file__).resolve().with_name("pregame-set.json")
SAFE = re.compile(r"japanese/(?:Common/Data|Gallery)/[A-Za-z0-9_.-]+")


def stage(manifest_file, stock_root, overlays, out):
    def absolute(path):
        return Path(os.path.abspath(path.expanduser()))

    manifest_file, stock_root, out = map(absolute, (manifest_file, stock_root, out))
    overlays = list(map(absolute, overlays))
    forbidden = [stock_root, manifest_file.parent, *overlays]
    if (out.exists() or out.resolve() != out or not out.parent.is_dir()
            or any(p == out or p in out.parents for p in forbidden)):
        raise ValueError("Choose a new stage outside the game, base pack, and overlays")
    manifest = json.loads(plain(manifest_file))
    specs = json.loads(plain(CONTRACT))
    seen = set()
    blobs = {}
    for spec in sorted(specs, key=lambda x: x["path"]):
        rel, before, after = (spec[k] for k in ("path", "original", "patched"))
        if not SAFE.fullmatch(rel) or rel.casefold() in seen:
            raise ValueError(f"Invalid or repeated pre-game path: {rel}")
        seen.add(rel.casefold())
        target = "game/" + rel
        payload = "payload/pregame-set/" + rel.removeprefix("japanese/") + ".zst"
        if (before == after or manifest["stock"].get(rel) != before
                or manifest["target"].get(target) != before
                or target in manifest["jobs"] or payload in manifest["pack"]
                or (manifest_file.parent / payload).exists()):
            raise ValueError(f"Unexpected baseline pack entry: {rel}")
        candidates = [p / rel for p in overlays if (p / rel).exists() or (p / rel).is_symlink()]
        if len(candidates) != 1:
            raise ValueError(f"Expected exactly one overlay for {rel}")
        stock_path, candidate = stock_root / rel, candidates[0]
        stock, translated = plain(stock_path), plain(candidate)
        if len(stock) != len(translated) or sha(stock) != before or sha(translated) != after:
            raise ValueError(f"Wrong stock or candidate digest: {rel}")
        blob = subprocess.check_output(
            ["zstd", "-q", "-19", "-T1", "-c", f"--patch-from={stock_path}", "--", str(candidate)])
        if subprocess.check_output(
                ["zstd", "-dqc", f"--patch-from={stock_path}"], input=blob) != translated:
            raise ValueError(f"Failed patch round trip: {rel}")
        blobs[payload] = blob
        manifest["target"][target] = after
        manifest["jobs"][target] = {"kind": "delta", "source": rel, "payload": payload}
        manifest["pack"][payload] = sha(blob)
    if not blobs:
        raise ValueError("No pre-game resources")
    out.mkdir(mode=0o700)
    for payload, blob in blobs.items():
        path = out / payload
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(blob)
    (out / "manifest.json").write_text(
        json.dumps(manifest, ensure_ascii=False, indent=1, sort_keys=True) + "\n", encoding="utf-8")
    return len(blobs), sum(map(len, blobs.values()))


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("base_manifest", type=Path)
    ap.add_argument("steam_jp_root", type=Path)
    ap.add_argument("new_output", type=Path)
    ap.add_argument("overlays", nargs="+", type=Path)
    args = ap.parse_args()
    try:
        n, size = stage(args.base_manifest, args.steam_jp_root, args.overlays, args.new_output)
    except (ValueError, KeyError, OSError, subprocess.CalledProcessError) as exc:
        ap.exit(1, f"{exc}\n")
    print(f"{n} verified deltas, {size} bytes")


if __name__ == "__main__":
    main()
