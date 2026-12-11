"""Rebuild room and fallback BGRA atlases from owned stock assets and editable tiles."""
import argparse
from functools import lru_cache
import json
from pathlib import Path
import string
import re

from audit_room_source_recovery import glyph_dictionary
from edit_kendo_caption import LEVELS,cell_lines,color,digest,material
from adt_codec import decode
from encode_adt import encode
from rebuild import atlas_bgra

ROOT = Path(__file__).resolve().parents[1]
PATH = r"japanese/(?:fallback-preview|glyph-banks/room[1-7a-g][0-9a-f]{3})-font([1-7])\.bgra"
PALETTE = {color(i): str(i) for i in range(5)}
CELLS = tuple(cell_lines(i) for i in range(324))
BLACK = color(0)*196
WORDS = tuple(n.to_bytes(2,"little") for n in LEVELS)
FONT = r"japanese/Common/Data/font([1-7])\.adt"
EXTRA_CHARS = "凭刃初勇厅墨士宗懂投抢捣携摞撕教旋枢框歉烂犯皇窃缺罪考莫蒙藉轴迦零骑“”"


def tiles(data):
    if len(data)!=262144:
        raise ValueError("Invalid atlas size")
    return tuple(b"".join(data[p:p+56] for p in rows) for rows in CELLS)


def patch(seed, changes):
    result = bytearray(seed)
    for i,pixels in changes.items():
        if not 0<=i<len(CELLS) or len(pixels)!=784:
            raise ValueError("Bad glyph tile")
        for row,p in enumerate(CELLS[i]):
            result[p:p+56]=pixels[row*56:(row+1)*56]
    return bytes(result)


def native_tile(atlas, i):
    return b"".join(atlas[20+p//2:20+p//2+28] for p in CELLS[i])


def native_patch(original, cells):
    atlas = bytearray(decode(original))
    if len(atlas)!=131092:
        raise ValueError("Unexpected native font section size")
    for i,art in cells.items():
        if not 0<=i<len(CELLS) or not re.fullmatch(r"[0-4]{196}",art):
            raise ValueError("Bad native glyph tile")
        for row,p in enumerate(CELLS[i]):
            atlas[20+p//2:20+p//2+28]=b"".join(WORDS[int(c)] for c in art[row*14:(row+1)*14])
    return encode(bytes(atlas),original[:4])


def glyph_pixels(row):
    rows = row["art"]
    if not isinstance(rows,list) or len(rows)!=14 or not all(
            isinstance(x,str) and re.fullmatch(r"[0-4]{14}",x) for x in rows):
        raise ValueError("Invalid editable five-level glyph design")
    return b"".join(color(int(p)) for row in rows for p in row)


def export(stock, base):
    m = json.loads((base/"manifest.json").read_text())
    text = (ROOT/"localization/text/zh-Hans.editorial.json").read_text()
    text += (ROOT/"localization/rooms/recovered-fixed-captions.json").read_text()+EXTRA_CHARS
    text += (ROOT/"localization/rooms/stock-visual-references.json").read_text()
    pool = glyph_dictionary(set(string.printable[:94])|set(re.findall(r"[\u3000-\u30ff\u3400-\u9fff\uff00-\uffef]|[“”·…]",text)))
    # Four hand-shaped variants are documented by the historical glyph correction.
    # Identify them from digest-pinned final chapter 2 native atlas, not from a path
    # or visual guess. Their exact shape is shared by the room and fallback atlases.
    def verify(rel,stage):
        return material(stock,base,m,rel,m["target"]["game/"+rel],
                        stock_atlas=f"japanese/Common/Data/font{stage}.adt")
    n = "japanese/glyph-banks/room2010-font2.bgra"
    art = tiles(verify(n,2))
    for i,ch in ((44,"什"),(40,"么"),(92,"没"),(280,"有")):
        pool[art[i]]={ch}
    seed_index = {}
    record = {"stock":{}, "designs":{}, "atlases":{}}
    ref = {}
    for stage in range(1,8):
        rel=f"japanese/Common/Data/font{stage}.adt"
        raw=(stock/rel).read_bytes()
        if digest(raw)!=m["stock"][rel]:
            raise ValueError("Wrong stock font")
        bgra=atlas_bgra(raw)
        if len(bgra)!=262144:
            raise ValueError("Bad original font")
        record["stock"][str(stage)]=m["stock"][rel]
        cells=tiles(bgra)
        ref[f"stock{stage}"]=(bgra,cells)
        for i,glyph in enumerate(cells):
            seed_index.setdefault(glyph,(stage,i))
    for k in sorted(m["jobs"]):
        rel=k.removeprefix("game/")
        found=re.fullmatch(PATH,rel) if k.startswith("game/") else None
        if not found:
            continue
        stage=int(found[1])
        asset=verify(rel,stage)
        target=tiles(asset)
        fallback=f"japanese/fallback-preview-font{stage}.bgra"
        opts=[f"stock{stage}"]+([fallback] if fallback in ref else [])
        seed=min(opts,key=lambda v:sum(a!=b for a,b in zip(target,ref[v][1],strict=True)))
        data,before=ref[seed]
        changes={}
        for i,(a,b) in enumerate(zip(before,target,strict=True)):
            if a==b:
                continue
            if b in seed_index:
                changes[str(i)]=list(seed_index[b])
            elif b in pool or b==BLACK:
                design=digest(b)[:20]
                art="".join(PALETTE[b[j:j+4]] for j in range(0,len(b),4))
                row={"labels":"".join(sorted(pool.get(b,()))),
                     "art":[art[j:j+14] for j in range(0,196,14)]}
                if record["designs"].setdefault(design,row)!=row:
                    raise ValueError("Glyph id collision")
                changes[str(i)]=design
            else:
                raise ValueError(f"Unattributed edited tile {rel} {i}")
        if patch(data,{int(i):target[int(i)] for i in changes})!=asset:
            raise ValueError(f"Atlas has an unsupported non-glyph change: {rel}")
        record["atlases"][rel]={"seed":seed,"release_sha256":digest(asset),"tiles":changes}
        ref[rel]=(asset,target)
    record["native_atlases"]={}
    for stage in range(1,8):
        key=f"japanese/Common/Data/font{stage}.adt"
        a=(stock/key).read_bytes()
        b=material(stock,base,m,key,m["target"]["game/"+key])
        native_a,native_b=decode(a),decode(b)
        entries, decoded={},{}
        for i in range(324):
            target=native_tile(native_b,i)
            if target==native_tile(native_a,i):
                continue
            art="".join(str(WORDS.index(target[j:j+2])) for j in range(0,392,2))
            palette_tile=b"".join(color(int(c)) for c in art)
            if palette_tile not in pool and palette_tile!=BLACK:
                raise ValueError(f"Unattributed edited native tile {key} {i}")
            design=digest(palette_tile)[:20]
            row={"labels":"".join(sorted(pool.get(palette_tile,()))),
                 "art":[art[j:j+14] for j in range(0,196,14)]}
            if record["designs"].setdefault(design,row)!=row:
                raise ValueError("Glyph id collision")
            entries[str(i)],decoded[i]=design,art
        if native_patch(a,decoded)!=b:
            raise ValueError(f"Native font did not rebuild byte-for-byte {key}")
        record["native_atlases"][key]={"release_sha256":digest(b),"tiles":entries}
    return record


def build(stock, record, edited=False):
    @lru_cache(maxsize=8)
    def original(stage):
        raw=(stock/f"japanese/Common/Data/font{stage}.adt").read_bytes()
        if digest(raw)!=record["stock"][str(stage)]:
            raise ValueError("Wrong stock atlas digest")
        a=atlas_bgra(raw)
        return a,tiles(a)
    @lru_cache(maxsize=None)
    def design(g):
        row=record["designs"][g]
        b=glyph_pixels(row)
        if not edited and digest(b)[:20]!=g:
            raise ValueError("Edited design requires --edited")
        return b
    result={}
    for name,row in sorted(record["atlases"].items()):
        m=re.fullmatch(PATH,name)
        if not m:
            raise ValueError("Unsafe output path")
        stage=int(m[1])
        seed=row["seed"]
        if seed==f"stock{stage}":
            data,_=original(stage)
        elif name.startswith("japanese/glyph-banks/") and seed==f"japanese/fallback-preview-font{stage}.bgra":
            data=result[seed]
        else:
            raise ValueError("Wrong atlas seed")
        edits={}
        for s, ident in row["tiles"].items():
            if isinstance(ident,list):
                st, ix=ident
                if not 1<=st<=7 or not 0<=ix<324:
                    raise ValueError("Bad stock tile reference")
                b=original(st)[1][ix]
            else:
                b=design(ident)
            edits[int(s)]=b
        result[name]=patch(data,edits)
        if not edited and digest(result[name])!=row["release_sha256"]:
            raise ValueError("Atlas rebuild differs from release")
    for name,row in sorted(record.get("native_atlases",{}).items()):
        m=re.fullmatch(FONT,name)
        if not m:
            raise ValueError("Unsafe native output path")
        stage=m[1]
        a=(stock/name).read_bytes()
        if digest(a)!=record["stock"][stage]:
            raise ValueError("Wrong native original")
        cells={}
        for i,g in row["tiles"].items():
            design(g)
            cells[int(i)]="".join(record["designs"][g]["art"])
        result[name]=native_patch(a,cells)
        if not edited and digest(result[name])!=row["release_sha256"]:
            raise ValueError("Native result differs from release")
    return result


def main():
    p=argparse.ArgumentParser(description=__doc__)
    q=p.add_subparsers(dest="command",required=True)
    for name, field in (("extract","base"),("build","recipe")):
        t=q.add_parser(name)
        for x in ("stock",field,"output"):
            t.add_argument(x,type=Path)
        if name=="build":
            t.add_argument("--edited",action="store_true")
    a=p.parse_args()
    s,o=a.stock.resolve(),a.output.resolve()
    if o.exists() or o.is_relative_to(s) or s.is_relative_to(o):
        p.error("Choose a new independent output")
    if a.command=="extract":
        if o.is_relative_to(a.base.resolve()):
            p.error("Output cannot intersect the pinned patch")
        r=export(s,a.base.resolve())
        build(s,r)
        with o.open("x",encoding="utf-8") as f:
            json.dump(r,f,sort_keys=True,ensure_ascii=False,indent=2)
            f.write("\n")
        print(len(r["atlases"]), "BGRA and",len(r["native_atlases"]),"native atlases;",len(r["designs"]),"editable designs")
    else:
        data=build(s,json.loads(a.recipe.read_text()),a.edited)
        o.mkdir()
        for rel,raw in data.items():
            path=o/rel
            path.parent.mkdir(parents=True,exist_ok=True)
            path.write_bytes(raw)
        print(len(data),"rebuilt atlases")


if __name__=="__main__":
    main()
