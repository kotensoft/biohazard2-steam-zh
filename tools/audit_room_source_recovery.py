"""Recover candidate Hanzi source by exact bitmap matching; never guess unknown glyphs."""
import argparse
from collections import Counter, defaultdict
from functools import lru_cache
import json
from pathlib import Path
import re
import struct
import subprocess
from xml.sax.saxutils import escape

from edit_kendo_caption import cell_lines, color, digest, material
from rebuild import atlas_bgra

CTRL = {0xF9: 2, 0xFA: 2, 0xFB: 2, 0xFC: 1, 0xFD: 2, 0xFE: 2}
SINGLE = {0: " ", 1: ".", 9:"「", 10:"」", 22: "：", 26: "！", 27: "？"} | {
    i: char for i,char in enumerate(" .___()_____0123456789:_," + '"!?_' +
                                  "ABCDEFGHIJKLMNOPQRSTUVWXYZ[/]\\-_abcdefghijklmnopqrstuvwxyz")
    if 29 <= i < 88 and char != "_"
} | {12+i: str(i) for i in range(10)}
# Shared small-glyph bank, visually transcribed for Steam JP and pinned below.
EE = {0x13:"…"} | {i:c for start, text in ((0x1e,"上右下左使用出弾来事開何銃力社爆小強発製刻大電先"),)
                     for i,c in enumerate(text,start)}
ROOT = Path(__file__).resolve().parents[1]


def glyph_dictionary(characters):
    chars = sorted(set(characters))
    stride, columns = 20, 48
    width, height = stride*columns, stride*((len(chars)+columns-1)//columns)
    if not chars:
        raise ValueError("Empty glyph candidate dictionary")
    def sheet(stroke):
        body = "".join(
            f'<text x="{i%columns*stride+10}" y="{i//columns*stride+15}" text-anchor="middle" '
            f'font-family="Noto Sans CJK SC" font-weight="bold" font-size="12" fill="#fff" '
            f'stroke="#fff" stroke-width="{stroke}" paint-order="stroke fill">{escape(c)}</text>'
            for i,c in enumerate(chars))
        svg = f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}">{body}</svg>'
        png = subprocess.run(["rsvg-convert"], input=svg.encode(), capture_output=True, check=True).stdout
        raw = subprocess.run(["ffmpeg", "-v", "error", "-f", "image2pipe", "-i", "pipe:0",
                              "-frames:v", "1", "-f", "rawvideo", "-pix_fmt", "rgba", "pipe:1"],
                             input=png, capture_output=True, check=True).stdout
        if len(raw) != 4*width*height:
            raise ValueError("Unexpected glyph sheet size")
        return raw
    fill, outline = sheet(0), sheet(1.25)
    shades = tuple(color(i) for i in range(5))
    inverse = defaultdict(set)
    for i, char in enumerate(chars):
        pixels = (4*((i//columns*stride+3+y)*width + i%columns*stride+3+x)+3
                  for y in range(14) for x in range(14))
        tile = b"".join(shades[4 if fill[k]>=210 else 3 if fill[k]>=130 else 2 if fill[k]>=70
                              else 1 if outline[k]>=65 else 0] for k in pixels)
        if tile != shades[0]*196:
            inverse[tile].add(char)
    return inverse


def glyph_map(atlas, candidates):
    if len(atlas) != 4*256*256:
        raise ValueError("Unexpected atlas size")
    result = {}
    for index in range(324):
        tile = b"".join(atlas[off:off+56] for off in cell_lines(index))
        found = candidates.get(tile, ())
        if len(found) == 1:
            result[index] = next(iter(found))
    return result


def slots(data, index):
    if len(data) < 100:
        return ()
    table = struct.unpack_from("<23I", data, 8)
    start = table[index]
    end = min((i for i in table if start < i <= len(data)), default=len(data))
    if not 100 <= start <= end-2:
        return ()
    n = struct.unpack_from("<H", data, start)[0]
    if not 2 <= n < end-start or n % 2:
        return ()
    offsets = struct.unpack_from("<"+"H"*(n//2), data, start)
    bounds = sorted(set(offsets)|{end-start})
    if tuple(sorted(offsets)) != offsets or offsets[0] < n or offsets[-1] >= end-start:
        return ()
    last = dict(zip(bounds, bounds[1:]))
    return tuple(data[start+i:start+last[i]] for i in offsets)


def tokens(data):
    """Return ordered visible spans and opcodes, retaining the terminator position."""
    parts = []
    # These four stock hatch rooms end a choice with FC FB00 and three
    # zeros, not a synthetic FE. Treat that existing tail as a fixed unit.
    tail=b"\xfc\xfb\0\0\0\0"
    hatch=len(data)==50 and data.startswith(b"\xfa\x02") and data.endswith(tail)
    limit=len(data)-len(tail) if hatch else len(data)
    # The paired 03/04 bytes are native style switches inside the narrow
    # darkroom sign shape only. Elsewhere use the original normal parser.
    sign=(data.startswith(b"\xfa\x02\xfc\0\0\0\x09") and
          b"\0\x03" in data[:25] and b"\x04\x0a" in data[:30])
    command=CTRL|{0x03:1,0x04:1} if sign else CTRL
    i = begin = 0
    while i < limit:
        b = data[i]
        if b in command:
            n = command[b]
            if i+n > limit:
                return None
            parts.append((data[begin:i], data[i:i+n]))
            i += n
            begin = i
            if b == 0xfe:
                return parts, i
        elif b <= 0xf0:
            i += 2 if b >= 0xee else 1
        else:
            return None
    if hatch and i==limit and i==begin:
        return parts+[(b"",tail)],len(data)
    if hatch and i==limit:
        return parts+[(data[begin:i],tail)],len(data)
    return None


def readable(wire, atlas, missing=None, glyph_tokens=False):
    chars = []
    i = 0
    while i < len(wire):
        start=i
        b = wire[i]
        if b < 0xee:
            ch = SINGLE.get(b)
            i += 1
        elif i+1 < len(wire):
            v = wire[i+1]
            ch = atlas.get((252 if b == 0xf0 else 0) + v) if b in (0xef,0xf0) else EE.get(v)
            i += 2
        else:
            return None
        if ch is None:
            if missing is None:
                return None
            missing[wire[start:i].hex()] += 1
        chars.append(ch)
    return None if None in chars else chars if glyph_tokens else "".join(chars)


def recover(original, translated, charmap, index, missing=None):
    before, after = slots(original, index), slots(translated, index)
    if len(before) != len(after):
        return (), Counter(unpaired_tables=1)
    records, counts = [], Counter()
    for n,(a,b) in enumerate(zip(before,after,strict=True)):
        if a.rstrip(b"\0") == b.rstrip(b"\0"):
            continue
        counts["changed"] += 1
        source, target = tokens(a), tokens(b)
        if not source or not target or [op for _,op in source[0]] != [op for _,op in target[0]]:
            counts["held_controls"] += 1
            continue
        glyphs = [readable(part,charmap,missing,glyph_tokens=True) for part,_ in target[0]]
        text = None if None in glyphs else ["".join(x) for x in glyphs]
        if text is None or not any(re.search(r"[\u3400-\u9fff]",line) for line in text):
            counts["held_unmapped"] += 1
            continue
        counts["pixel_matched"] += 1
        row={"section":index,"slot":n,"zh_spans":text,
             "stock_slot_sha256":digest(a),"target_slot_sha256":digest(b)}
        if any(len(a)!=len(b) for a,b in zip(text,glyphs,strict=True)):
            row["ligatures"]=glyphs
        records.append(row)
    return records, counts


def audit(stock, base):
    manifest = json.loads((base/"manifest.json").read_text())
    shared = "japanese/Common/Data/font0.adt"
    if (digest((stock/shared).read_bytes()) != manifest["stock"][shared]
            or manifest["target"]["game/"+shared] != manifest["stock"][shared]):
        raise ValueError("Shared small-glyph font changed")
    editorial = (ROOT/"localization/text/zh-Hans.editorial.json").read_text()
    late = json.loads((ROOT/"localization/rooms/late-captions.json").read_text())
    chars = re.findall(r"[\u3000-\u30ff\u3400-\u9fff\uff00-\uffef]|[·…]", editorial+json.dumps(late,ensure_ascii=False))
    candidates = glyph_dictionary(chars)
    for fixture in late:
        for char, glyph in fixture["glyphs"].items():
            p = b"".join(color(int(value)) for row in glyph["art"] for value in row)
            if char not in candidates.get(p, ()):
                raise ValueError("Local font/render configuration does not reproduce the reference glyphs")
    sources = json.loads((ROOT/"localization/rooms/stock-visual-references.json").read_text())
    sources["2"].update({"efeb":"S.","f012":"T.","f013":"A.","f014":"R."})
    for stage, refs in sources.items():
        name = f"japanese/Common/Data/font{stage}.adt"
        original = (stock/name).read_bytes()
        if digest(original) != manifest["stock"][name]:
            raise ValueError("Stock reference font changed")
        atlas = atlas_bgra(original)
        for key,char in refs.items():
            code = int(key,16)
            prefix, i = divmod(code,256)
            i += 252 if prefix==0xf0 else 0
            if prefix not in (0xef,0xf0) or i>=324 or not (len(char)==1 or char in ("S.","T.","A.","R.")):
                continue
            p = b"".join(atlas[off:off+56] for off in cell_lines(i))
            if any(p[j:j+3]!=b"\0"*3 for j in range(0,len(p),4)):
                candidates[p].add(char)
    # Include the authenticated editable designs. A shared shape with two
    # Unicode labels remains ambiguous and is not silently normalized.
    designs_file = ROOT/"localization/rooms/room-glyph-atlases.json"
    if designs_file.is_file():
        for key,row in json.loads(designs_file.read_text())["designs"].items():
            art = "".join(row["art"])
            if not re.fullmatch(r"[0-4]{196}",art):
                raise ValueError("Malformed validated shape")
            pixels = b"".join(color(int(v)) for v in art)
            if digest(pixels)[:20] != key:
                raise ValueError("Glyph catalog fingerprint changed")
            candidates[pixels].update(row["labels"])
    @lru_cache(maxsize=256)
    def mapping(name, stage):
        data = material(stock,base,manifest,name,manifest["target"]["game/"+name],
                        stock_atlas=f"japanese/Common/Data/font{stage}.adt")
        return glyph_map(atlas_bgra(data) if name.endswith(".adt") else data,candidates)
    totals, report, unknown = Counter(), {}, Counter()
    for key in sorted(manifest["jobs"]):
        m = re.fullmatch(r"game/(japanese/Pl[01]/Rdt/ROOM([1-7A-G][0-9A-F]{3})\.RDT)",key)
        if not m:
            continue
        path, name = m.groups()
        stage = "1234567ABCDEFG".index(name[0])%7+1
        local = f"japanese/glyph-banks/room{name.lower()}-font{stage}.bgra"
        fallback = f"japanese/fallback-preview-font{stage}.bgra"
        main = f"japanese/Common/Data/font{stage}.adt"
        atlas = next((v for v in (local,fallback,main) if "game/"+v in manifest["jobs"]),None)
        if not atlas:
            totals["held_no_atlas_rooms"] += 1
            continue
        a, b = (stock/path).read_bytes(), material(stock,base,manifest,path,manifest["target"][key])
        total = []
        for section in (13,14):
            rows, counts = recover(a,b,mapping(atlas,stage),section,unknown)
            total.extend(rows)
            totals.update(counts)
        if total:
            report[path] = total
    return {"counts":dict(totals), "room_count":len(report), "candidate_spans":report, "unmapped_code_usage":dict(unknown.most_common())}


def main():
    p = argparse.ArgumentParser(description=__doc__)
    for field in ("stock","base","output"):
        p.add_argument(field,type=Path)
    a = p.parse_args()
    stock,base,output = (x.resolve() for x in (a.stock,a.base,a.output))
    if output.exists() or any(output.is_relative_to(src) for src in (stock,base)):
        p.error("Select a new report file outside the inputs")
    r = audit(stock,base)
    with output.open("x",encoding="utf-8") as writer:
        json.dump(r,writer,ensure_ascii=False,indent=2)
        writer.write("\n")
    print(r["counts"], r["room_count"], list(r["unmapped_code_usage"].items())[:24])


if __name__ == "__main__":
    main()
