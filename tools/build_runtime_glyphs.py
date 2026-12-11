"""Build transparent runtime glyph overlays and the inventory description banks."""
import argparse
from collections import defaultdict
import json
from pathlib import Path
import re
import struct

from audit_room_source_recovery import glyph_dictionary
from build_room_glyph_atlases import CELLS,patch
from edit_kendo_caption import LEVELS,color,digest
from adt_codec import decode

ROOT=Path(__file__).resolve().parents[1]
CLEAR=bytes(262144)
LEGACY_PALETTE=tuple(bytes.fromhex(h) for h in
   ("00000000","4a3139ff","9cadadff","bdceceff","cededeff"))
ORDINAL={color(i):i for i in range(5)}
KNOWN_NAMES={"private-feedback.bgra","private-small-key.bgra","private-pickup.bgra",
             "private-document-names.bgra","private-typewriter.bgra"}
LATIN=set(" .-()/0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz&×「」（）")


def designs(chrs):
    out={}
    for tile,chars in glyph_dictionary(chrs).items():
        pixels=tuple(ORDINAL[tile[i:i+4]] for i in range(0,len(tile),4))
        for ch in chars:
            if ch in out:
                raise ValueError("One letter renders to multiple shapes")
            out[ch]=pixels
    return out


def overlay(cells, shapes):
    return patch(CLEAR,{int(cell):b"".join(LEGACY_PALETTE[v] for v in shapes[ch])
                        for cell,ch in cells.items()})


def cards(rows):
    seen=set()
    entries=[]
    for row in rows:
        index=int(row["item_id"],16)
        line=row["chinese_lines"]
        if index in seen or not 0<=index<=255 or not line:
            raise ValueError("Invalid inventory description")
        seen.add(index)
        needed=set(line)-LATIN
        if len(needed)>90 or any(ord(ch)<128 for ch in needed):
            raise ValueError("Unexpected inventory description symbol")
        entries.append((index,needed))
    banks=[]
    for kind, needed in sorted(entries,key=lambda r:(-len(r[1]),r[0])):
        matches=[(len(needed-k),i) for i,(k,_) in enumerate(banks) if len(k|needed)<=90]
        if matches:
            i=min(matches)[1]
            banks[i][0].update(needed)
            banks[i][1].append(kind)
        else:
            banks.append((needed.copy(),[kind]))
    return banks


def desc_seed(raw):
    data=decode(raw)
    if len(data)!=131107 or digest(raw)!="63e69d77a86dbba615d4ba8cfb28d1af921760f499a12ed6a9b3fb19eaf1f7c7":
        raise ValueError("Incorrect shared original font")
    out=bytearray()
    for v, in struct.iter_unpack("<H",data[20:131092]):
        b,g,r=(v>>10)&31,((v>>5)&31)*2,v&31
        out.extend(((b<<3)|(b>>2),(g<<2)|(g>>4),(r<<3)|(r>>2),255 if v else 0))
    return bytes(out)


def desc_bank(seed, mapping, shapes):
    lookup=(bytes(4),)+tuple(color(i) for i in range(1,5))
    return patch(seed,{cell:b"".join(lookup[v] for v in shapes[ch]) for ch,cell in mapping.items()})


def result_overlay(spec,edited=False):
    if len(spec["rows"])!=15:
        raise ValueError("Unexpected result-label arrangement")
    art={}
    for row,s in enumerate(spec["rows"]):
        if not 0<len(s["cells"])<=18 or s["text"]!="".join(x["character"] for x in s["cells"]):
            raise ValueError("Result labels do not match their art cells")
        for col,definition in enumerate(s["cells"]):
            ink=bytes.fromhex(definition["ink_bgr"])
            rows=definition["alpha_rows"]
            if len(ink)!=3 or len(rows)!=14 or not all(re.fullmatch(r"(?:--|[0-9a-f]{2}){14}",x) for x in rows):
                raise ValueError("Invalid result-label glyph art")
            src="".join(rows)
            art[18*row+col]=b"".join(bytes(4) if src[i:i+2]=="--" else
                                      ink+bytes.fromhex(src[i:i+2]) for i in range(0,392,2))
    built=patch(CLEAR,art)
    if not edited and digest(built)!=spec["release_sha256"]:
        raise ValueError("Result-label art differs from release")
    return built


def bundle(stock, inputs, desc):
    valid=set(inputs)<=KNOWN_NAMES|{"qa-inventory-name-only.bgra"}
    if not valid:
        raise ValueError("Unexpected runtime overlay name")
    banks=cards(desc)
    chrs=set(ch for bank,_ in banks for ch in bank) | set(ch for x in inputs.values() for ch in x.values())
    shapes=designs(chrs)
    result={"japanese/"+k:overlay(value,shapes) for k,value in inputs.items() if k in KNOWN_NAMES}
    seed=desc_seed((stock/"japanese/Common/Data/font0.adt").read_bytes())
    inv=inputs["qa-inventory-name-only.bgra"]
    by_cell={int(i):ch for i,ch in inv.items()}
    result["japanese/qa-inventory-name-only.bgra"]=patch(seed,{i:b"".join(
        bytes(4) if v==0 else color(v) for v in shapes[ch]) for i,ch in by_cell.items()})
    for i,(letters,_) in enumerate(banks):
        mapping=dict(zip(sorted(letters),range(0x90+36,0xea+36)))
        result[f"japanese/qa-desc-{i:02}.bgra"]=desc_bank(seed,mapping,shapes)
    return result


def main():
    p=argparse.ArgumentParser(description=__doc__)
    for x in ("stock","manifest","output"):
        p.add_argument(x,type=Path)
    p.add_argument("--edited",action="store_true")
    opts=p.parse_args()
    s,o=opts.stock.resolve(),opts.output.resolve()
    if o.exists() or o.is_relative_to(s) or s.is_relative_to(o):
        p.error("Select a new independent destination")
    m=json.loads(opts.manifest.read_text())
    src=ROOT/"localization/text"
    inputs=json.loads((src/"runtime-glyphs.json").read_text())
    desc=json.loads((src/"inventory-descriptions.json").read_text())
    assets=bundle(s,inputs,desc)
    result=json.loads((src/"runtime-result-art.json").read_text())
    assets["japanese/private-result-labels.bgra"]=result_overlay(result,opts.edited)
    wrong=[n for n,v in assets.items() if digest(v)!=m["target"]["game/"+n]]
    if wrong and not opts.edited:
        p.error("Different from release: "+", ".join(wrong))
    o.mkdir()
    for n,v in assets.items():
        f=o/n;f.parent.mkdir(parents=True,exist_ok=True);f.write_bytes(v)
    print(len(assets),"runtime overlay atlases;",len(assets)-len(wrong),"exact release matches")


if __name__=="__main__":
    main()
