"""Rebuild one editable Kendo caption and its room-local glyphs.

Input is a ZIP-extracted, verified 0.6.4 base pack plus the caller's Steam
installation. The output is an overlay for a new test copy, not an installer.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "windows"))
sys.path.insert(0, str(ROOT / "linux"))
from compression import zstd
from rebuild import bank

BACKING = {
    0: ("7e24172f6525ee4a22a896c11c1bf3c62c9a022c97e814b9a260889cc1e09320",
        "d7891358ea542d34faa2d56d7d43940a5b1ad53e10d581566dff971c2235aa84"),
    1: ("6a608ac39a653cbb2bc04345dba1ec9b2a0f02257de99f0d6050486f96d1d211",
        "00b59805cc75f659b61be47e430e1ff85fdcc0ad1474a43c2c78f012679d26c1"),
}
LINE = "你是谁！"
CODES = dict(zip(LINE, (b"\xef\xa1", b"\xef\xa2", b"\xef\xa3", b"\x1a"), strict=True))
START = b"\xfa\x00\xfc" + bytes(7)
END = b"\xfa\x01\xfe\x57"
ORIGINAL = START + b"".join(CODES[x] for x in LINE) + END
LEVELS = (0, 0x24C7, 0x4EB5, 0x5F39, 0x677B)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def material(root, base, manifest, name, expected, *,
             stock_atlas="japanese/Common/Data/font1.adt"):
    entry = manifest["jobs"]["game/" + name]
    src, blob = entry["source"], entry["payload"]
    if (src not in (name, stock_atlas) or
            not re.fullmatch(r"payload/\d{4}\.zst", blob)):
        raise ValueError("Unsupported input manifest")
    stock_file = root / src
    raw = stock_file.read_bytes()
    inp = (base / blob).read_bytes()
    if (digest(raw) != manifest["stock"][src] or
            digest(inp) != manifest["pack"][blob] or len(inp) > 2**21):
        raise ValueError("Stock or patch digest mismatch")
    ref = bank(stock_file) if entry["kind"] == "atlas" else raw
    decoder = zstd.ZstdDecompressor(zstd_dict=zstd.ZstdDict(ref, is_raw=True).as_prefix,
                                   options={zstd.DecompressionParameter.window_log_max: 22})
    out = decoder.decompress(inp, max_length=2**20)
    if not decoder.eof or decoder.unused_data or digest(out) != expected:
        raise ValueError("Base asset does not match the editable recipe")
    return out


def cell_lines(idx):
    if not 0 <= idx < 324:
        raise ValueError("Invalid glyph cell")
    x, y = idx % 18 * 14, idx // 18 * 14
    return tuple(4 * ((y + j) * 256 + x) for j in range(14))


def color(level):
    v = LEVELS[level]
    b, g, r = (v >> 10) & 31, 2 * ((v >> 5) & 31), v & 31
    return bytes(((b << 3) | (b >> 2), (g << 2) | (g >> 4), (r << 3) | (r >> 2), 255))


def modify_caption(rdt, atlas, text, art):
    if len(atlas) != 262144 or len(rdt) < 100 or len(text) != len(LINE):
        raise ValueError("Text extent or asset size mismatch")
    # Pin the exact native message table and slot without touching timings.
    offsets = struct.unpack_from("<23I", rdt, 8)
    start = offsets[13]
    finish = min((q for q in offsets if start < q <= len(rdt)), default=len(rdt))
    if not 100 <= start <= finish - 6:
        raise ValueError("Missing native room caption table")
    table, lo, hi = struct.unpack_from("<HHH", rdt, start)
    if not 6 <= table <= lo < hi <= finish-start or rdt[start+lo:start+hi] != ORIGINAL:
        raise ValueError("Different caption/control layout")
    art = dict(art)
    missing = set(text) - CODES.keys()
    if art.keys() != missing:
        raise ValueError("Supply a 14×14 pattern for each new character only")
    out = bytearray(atlas)
    enc = dict(CODES)
    new = {}
    if len(missing) > 3:
        raise ValueError("This edit would exceed the room-local glyph limit")
    used = set()
    for ch in sorted(missing):
        rows = art[ch]
        if len(ch) != 1 or not isinstance(rows, list) or len(rows) != 14 or any(
                not isinstance(row, str) or not re.fullmatch(r"[0-4]{14}", row) for row in rows):
            raise ValueError("Malformed glyph pattern")
        idx = next((i for i in range(0xA1, 0xF8)
                    if i not in used and bytes((0xEF, i)) not in rdt), None)
        if idx is None:
            raise ValueError("No unreferenced room-local cell")
        pixels = b"".join(color(int(c)) for row in rows for c in row)
        if pixels == color(0) * 196 or any(
                pixels == b"".join(atlas[j:j+56] for j in cell_lines(i)) for i in range(324)):
            raise ValueError("New glyph is empty or already present in the bank")
        for y, offset in enumerate(cell_lines(idx)):
            out[offset:offset+56] = pixels[y*56:(y+1)*56]
        used.add(idx)
        enc[ch] = bytes((0xEF, idx))
        new[ch] = idx
    changed = START + b"".join(enc[ch] for ch in text) + END
    if len(changed) != len(ORIGINAL):
        raise ValueError("A new encoding changed the native caption length")
    return rdt[:start+lo] + changed + rdt[start+hi:], bytes(out), new


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for field in ("stock", "base", "recipe", "output"):
        parser.add_argument(field, type=Path)
    parser.add_argument("--actor", choices=(0, 1), type=int, required=True)
    a = parser.parse_args()
    stock, base, out = a.stock.resolve(), a.base.resolve(), a.output.resolve()
    if out.exists() or any(out == q or out.is_relative_to(q) or q.is_relative_to(out)
                           for q in (stock, base)):
        raise SystemExit("Output must be a new independent directory; game/base untouched.")
    i = a.actor
    rdt = f"japanese/Pl{i}/Rdt/ROOM101{i}.RDT"
    atlas = f"japanese/glyph-banks/room101{i}-font1.bgra"
    manifest = json.loads((base / "manifest.json").read_text(encoding="utf-8"))
    recipe = json.loads(a.recipe.read_text(encoding="utf-8"))
    before = [material(stock, base, manifest, rel, expected)
              for rel, expected in zip((rdt, atlas), BACKING[i], strict=True)]
    r, b, cells = modify_caption(*before, recipe["text"], recipe["glyphs"])
    out.mkdir()
    info = {"text": recipe["text"], "new_cells": cells, "assets": {}}
    for rel, src, data in zip((rdt, atlas), before, (r, b), strict=True):
        dst = out / rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_bytes(data)
        info["assets"][rel] = {"base_sha256": digest(src), "overlay_sha256": digest(data)}
    (out / "manifest.json").write_text(json.dumps(info, ensure_ascii=False, indent=2) + "\n",
                                       encoding="utf-8")
    print(json.dumps(info, ensure_ascii=False))


if __name__ == "__main__":
    main()
