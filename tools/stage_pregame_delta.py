#!/usr/bin/env python3
"""Stage the tested title-menu delta for the stock-JP Linux installer."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess

STOCK = "japanese/Common/Data/tmoji.bin"
TARGET = f"game/{STOCK}"
PAYLOAD = "payload/pregame-title-v1.zst"
STOCK_SHA = "4b85d8770c7d99b2dd85db4a90f903f673a62fa0e3fb9a49acb042fba1b2f9af"
TARGET_SHA = "5292f33d0559117c5ef73be94313cc9bee6260a766fa3a95ee3297d801c7b354"
SIZE = 99936


def sha(data):
    return hashlib.sha256(data).hexdigest()


def plain(path):
    if path.resolve(strict=True) != path or not path.is_file():
        raise ValueError(f"Expected an ordinary file, not a symlink: {path}")
    return path.read_bytes()


def stage(manifest_file, stock_root, candidate, out):
    manifest_file, stock_root, candidate, out = (
        p.expanduser().absolute() for p in (manifest_file, stock_root, candidate, out))
    if (out.resolve() != out or out.exists() or not out.parent.is_dir()
            or stock_root == out or stock_root in out.parents
            or manifest_file.parent == out or manifest_file.parent in out.parents):
        raise ValueError("Choose a new output directory outside the stock game and base pack")
    stock_file = stock_root / STOCK
    stock, translated = plain(stock_file), plain(candidate)
    if len(stock) != SIZE or len(translated) != SIZE:
        raise ValueError("Unexpected title-atlas length")
    if sha(stock) != STOCK_SHA or sha(translated) != TARGET_SHA:
        raise ValueError("Title atlas does not match the tested JP/Chinese revision")
    manifest = json.loads(plain(manifest_file))
    if (manifest["stock"].get(STOCK) != STOCK_SHA
            or manifest["target"].get(TARGET) != STOCK_SHA
            or TARGET in manifest["jobs"] or PAYLOAD in manifest["pack"]
            or (manifest_file.parent / PAYLOAD).exists()):
        raise ValueError("Base pack is not an unmodified stock-title installation manifest")
    blob = subprocess.check_output(
        ["zstd", "-q", "-19", "-T1", "-c", f"--patch-from={stock_file}", "--", str(candidate)])
    restored = subprocess.check_output(
        ["zstd", "-dqc", f"--patch-from={stock_file}"], input=blob)
    if restored != translated:
        raise ValueError("Generated delta did not reconstruct the tested title atlas")
    manifest["target"][TARGET] = TARGET_SHA
    manifest["jobs"][TARGET] = {"kind": "delta", "source": STOCK, "payload": PAYLOAD}
    manifest["pack"][PAYLOAD] = sha(blob)
    out.mkdir(mode=0o700)
    (out / "payload").mkdir()
    (out / PAYLOAD).write_bytes(blob)
    (out / "manifest.json").write_text(
        json.dumps(manifest, ensure_ascii=False, indent=1, sort_keys=True) + "\n",
        encoding="utf-8")
    return len(blob), sha(blob)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("base_manifest", type=Path)
    ap.add_argument("steam_jp_root", type=Path)
    ap.add_argument("candidate_atlas", type=Path)
    ap.add_argument("new_output", type=Path)
    a = ap.parse_args()
    try:
        size, digest = stage(a.base_manifest, a.steam_jp_root, a.candidate_atlas, a.new_output)
    except (ValueError, KeyError, OSError, subprocess.CalledProcessError) as e:
        ap.exit(1, f"{e}\n")
    print(f"{size} bytes of verified delta; sha256={digest}")


if __name__ == "__main__":
    main()
