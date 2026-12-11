"""Build authored room captions using a verified Steam copy and shared base font."""
import argparse
import json
from pathlib import Path
import re
import struct

from edit_kendo_caption import cell_lines, color, digest, material

ROOT = Path(__file__).resolve().parents[1]
FONT6 = "japanese/fallback-preview-font6.bgra"
FONT6_SHA = "7dde12e0994f03609a927e254aab3b449c61a11a0d446f1310fbfa35325ec59b"
STOCK_DIGEST = {
    "F16": "3f23b7852f649b442c052b6d3cef5e6b0fb6ed7b9669340ffe0be48444d3c5d4",
    "F17": "d774c639d1370c733c1f51f808e853311d83194f9b60adadda34a987e888c8b7",
}
LOCAL_CELLS = {"F16": range(161, 164), "F17": range(161, 171)}
LAYOUT = {
    "F16": ((0, b"\xfa\x02\xfc"+bytes(6), b"", 24),),
    "F17": ((0, b"\xfa\x02\xfc"+bytes(5), b"", 23),
            (1, b"\xfa\x02"+bytes(6), b"\0\0\xfc\0\0", 33)),
}


def render(stock, shared, recipe):
    name = recipe["room"]
    requests = LAYOUT[name]
    if digest(stock) != STOCK_DIGEST[name] or digest(shared) != FONT6_SHA:
        raise ValueError("Incompatible stock room or shared atlas")
    if len(shared) != 262144 or len(requests) != len(recipe["captions"]):
        raise ValueError("Invalid caption table or shared atlas size")
    offsets = struct.unpack_from("<23I", stock, 8)
    start = offsets[13]
    end = min((p for p in offsets if start < p <= len(stock)), default=len(stock))
    count = struct.unpack_from("<H", stock, start)[0]
    if count != 2 * len(requests) or not 100 <= start < end:
        raise ValueError("Missing expected caption slots")
    pointers = struct.unpack_from("<"+"H"*(count//2), stock, start)
    if tuple(sorted(set(pointers))) != pointers or pointers[0] < count:
        raise ValueError("Invalid caption slot pointers")
    mapping = {key: bytes.fromhex(code) for key, code in recipe["shared_codes"].items()}
    if any(len(key) != 1 or not (code == b"\x1a" or
            len(code) == 2 and code[0] in (239, 240) and code[1] < 252)
           for key, code in mapping.items()):
        raise ValueError("Invalid shared character encoding")
    atlas, data = bytearray(shared), bytearray(stock)
    occupied = {c for c in mapping.values()}
    for ch, glyph in recipe["glyphs"].items():
        cell, rows = glyph["slot"], glyph["art"]
        if len(ch) != 1 or ch in mapping or cell not in LOCAL_CELLS[name] or (
                len(rows) != 14 or not all(re.fullmatch(r"[0-4]{14}", row) for row in rows)
                or all(row == "0"*14 for row in rows)):
            raise ValueError("Invalid room-local glyph")
        code = bytes((239, cell))
        if code in occupied:
            raise ValueError("Duplicate glyph cell")
        occupied.add(code)
        mapping[ch] = code
        for off, row in zip(cell_lines(cell), rows, strict=True):
            atlas[off:off+56] = b"".join(color(int(x)) for x in row)
    for (idx, header, separator, capacity), lines in zip(requests, recipe["captions"], strict=True):
        if len(lines) != 1 + bool(separator) or not all(isinstance(x, str) and x for x in lines):
            raise ValueError("Keep the number of lines in the native layout")
        if any(ch not in mapping for line in lines for ch in line):
            raise ValueError("Provide a glyph for every new character")
        rendered = header + separator.join(b"".join(mapping[ch] for ch in line)
                                            for line in lines) + b"\xfe"
        if len(rendered) > capacity:
            raise ValueError("Text exceeds native subtitle space")
        pos = start + pointers[idx]
        stop = start + pointers[idx+1] if idx+1 < len(pointers) else end
        if pos + capacity > stop or stock[pos:pos+2] != b"\xfa\x02":
            raise ValueError("Caption crosses a native slot boundary")
        data[pos:pos+capacity] = rendered.ljust(capacity, b"\0")
    return bytes(data), bytes(atlas)


def build(stock, base, recipe_file, output):
    s, b, o = (p.resolve() for p in (stock, base, output))
    if o.exists() or any(o.is_relative_to(p) or p.is_relative_to(o) for p in (s, b)):
        raise ValueError("Use a new independent output directory; no in-place updates")
    manifest = json.loads((b / "manifest.json").read_text())
    shared = material(s, b, manifest, FONT6, FONT6_SHA, stock_atlas="japanese/Common/Data/font6.adt")
    results = {}
    recipes = json.loads(recipe_file.read_text(encoding="utf-8"))
    if not recipes or len({r["room"] for r in recipes}) != len(recipes):
        raise ValueError("Expected one recipe per room family")
    for recipe in recipes:
        for n in (0, 1):
            name = recipe["room"] + str(n)
            room = f"japanese/Pl{n}/Rdt/ROOM{name}.RDT"
            glyph = f"japanese/glyph-banks/room{name.lower()}-font6.bgra"
            raw = (s / room).read_bytes()
            rdt, atlas = render(raw, shared, recipe)
            results.update({room: rdt, glyph: atlas})
    o.mkdir()
    for name, data in results.items():
        path = o / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
    return {name: digest(data) for name, data in results.items()}


def main():
    p = argparse.ArgumentParser(description=__doc__)
    for name in ("stock", "base", "output"):
        p.add_argument(name, type=Path)
    p.add_argument("--recipe", default=ROOT/"localization/rooms/late-captions.json", type=Path)
    a = p.parse_args()
    print(json.dumps(build(a.stock, a.base, a.recipe, a.output), indent=2))


if __name__ == "__main__":
    main()
