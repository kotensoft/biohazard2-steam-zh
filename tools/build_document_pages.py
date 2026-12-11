"""Build the in-game file pages from editable Hanzi without copying stock artwork."""
import argparse
from html import escape
import json
from pathlib import Path
import re
import struct
import subprocess
import unicodedata

from edit_kendo_caption import digest
from adt_codec import decode
from encode_adt import encode

ROOT=Path(__file__).resolve().parents[1]


def split(blob):
    if len(blob)<=128:
        raise ValueError("Short file-page container")
    words=struct.unpack_from("<32I",blob)
    ends=[i for i in words[1:] if i]
    offsets=[0,*ends]
    if (words[0] or not ends or words[1+len(ends):]!=tuple(0 for _ in words[1+len(ends):])
            or words[1:1+len(ends)]!=tuple(ends) or ends[-1]!=len(blob)-128
            or any(y<=x for x,y in zip(offsets,offsets[1:]))):
        raise ValueError("Invalid file-page table")
    return [blob[128+x:128+y] for x,y in zip(offsets,offsets[1:])]


def pack(chunks):
    ends=[0]
    for page in chunks:
        ends.append(ends[-1]+len(page))
    if len(ends)>32:
        raise ValueError("Too many pages")
    return struct.pack("<32I",*(ends+[0]*(32-len(ends))))+b"".join(chunks)


def tim4(raw):
    if len(raw)<64:
        raise ValueError("Short document texture")
    magic,mode,table=struct.unpack_from("<3I",raw)
    colors,count=struct.unpack_from("<2H",raw,16)
    if magic!=16 or mode!=8 or colors!=16 or count!=1 or table!=44:
        raise ValueError("Unsupported indexed document texture")
    start=8+table
    size,_,_,width_words,height=struct.unpack_from("<IHHHH",raw,start)
    if start+size!=len(raw) or (width_words,height)!=(64,256) or size!=12+32768:
        raise ValueError("Wrong document texture dimensions")
    palette=[tuple(((v>>c)&31)*255//31 for c in (0,5,10)) for v in struct.unpack_from("<16H",raw,20)]
    ix=[i for pair in raw[start+12:] for i in (pair&15,pair>>4)]
    return start+12,palette,ix


def mask(text,stroke):
    svg=(f'<svg xmlns="http://www.w3.org/2000/svg" width="256" height="256">'
         f'<g font-family="Noto Serif CJK SC" font-size="14" font-weight="700" fill="#fff" '
         f'stroke="#fff" stroke-width="{stroke}">{text}</g></svg>')
    png=subprocess.run(["rsvg-convert"],input=svg.encode(),capture_output=True,check=True).stdout
    raw=subprocess.run(["ffmpeg","-v","error","-f","image2pipe","-i","pipe:0",
                        "-frames:v","1","-f","rawvideo","-pix_fmt","rgba","pipe:1"],
                       input=png,capture_output=True,check=True).stdout
    if len(raw)!=256*256*4:
        raise ValueError("Unexpected rendered mask")
    return raw[3::4]


def draw(raw,lines,title):
    start,palette,original=tim4(raw)
    black=palette.index((0,0,0))
    main=palette.index((180,189,172))
    edge=palette.index((24,24,32))
    first=min(i//256 for i,p in enumerate(original) if max(palette[p])>=60)
    y0=first+10 if title else max(12,first+10)
    pieces=[]
    for i,line in enumerate(lines):
        if not line:
            continue
        anchor="middle" if title else "start"
        if isinstance(line,list):
            if len(line)!=2 or line[0]!="right":
                raise ValueError("Unsupported text alignment")
            anchor,line="end",line[1]
        if (not isinstance(line,str) or y0+i*16>=256 or
                sum(14 if unicodedata.east_asian_width(c) in ("W","F") else 14*.72 for c in line)>234):
            raise ValueError("Translated document would clip")
        x={"middle":128,"end":245,"start":11}[anchor]
        pieces.append(f'<text x="{x}" y="{y0+i*16}" text-anchor="{anchor}">{escape(line)}</text>')
    shape="".join(pieces)
    ink,shadow=mask(shape,0),mask(shape,1.55)
    if any(shadow[r*256+x]>=35 for r in range(256) for x in (0,1,254,255)):
        raise ValueError("Document text touches border")
    bases=[idx for idx,clr in enumerate(palette) if sum(clr)<=sum(palette[main]) and idx!=black]
    aa=[]
    for a in range(256):
        rgb=tuple(v*a//255 for v in palette[main])
        aa.append(min(bases,key=lambda j:sum((u-v)**2 for u,v in zip(palette[j],rgb,strict=True))))
    pixels=[main if a>=168 else aa[a] if a>=53 else edge if b>=58 else black for a,b in zip(ink,shadow,strict=True)]
    out=raw[:start]+bytes(a|(b<<4) for a,b in zip(pixels[::2],pixels[1::2],strict=True))
    return out


def rebuild(raw, pages):
    before=split(raw)
    if set(pages)!=set(str(i) for i in range(2,len(before))):
        raise ValueError("Incomplete document page list")
    after=before.copy()
    for key,lines in pages.items():
        i=int(key)
        native=decode(before[i])
        if lines is None:
            _,palette,ix=tim4(native)
            if any(max(palette[j]) for j in ix):
                raise ValueError("A blank page is not blank in the original")
        else:
            painted=draw(native,lines,i==2)
            after[i]=encode(painted,before[i][:4])
            if decode(after[i])!=painted:
                raise ValueError("ADT encoding did not round trip")
    return pack(after)


def build(stock, before, target, docs):
    results={}
    for key,pages in sorted(docs.items()):
        if not re.fullmatch(r"0[0-9a-f]|1[0-8]",key):
            raise ValueError("Unexpected document identifier")
        rel=f"japanese/Common/file/file{key}.bin"
        raw=(stock/rel).read_bytes()
        if digest(raw)!=before[rel]:
            raise ValueError("Unexpected original document")
        result=rebuild(raw,pages)
        results[rel]=(result,digest(result)==target["game/"+rel])
    return results


def main():
    p=argparse.ArgumentParser(description=__doc__)
    for a in ("stock","manifest","output"):
        p.add_argument(a,type=Path)
    p.add_argument("--text",type=Path,default=ROOT/"localization/text/zh-Hans.editorial.json")
    p.add_argument("--edited",action="store_true")
    o=p.parse_args()
    s,d=o.stock.resolve(),o.output.resolve()
    if d.exists() or d.is_relative_to(s) or s.is_relative_to(d):
        p.error("Use a new independent output directory")
    m=json.loads(o.manifest.read_text())
    r=build(s,m["stock"],m["target"],json.loads(o.text.read_text())["document_pages"])
    misses=[k for k,(_,yes) in r.items() if not yes]
    if misses and not o.edited:
        p.error("Documents differing from the release: "+", ".join(misses))
    d.mkdir()
    for file,(data,_) in r.items():
        out=d/file
        out.parent.mkdir(parents=True,exist_ok=True)
        out.write_bytes(data)
    print(len(r),"rendered documents",len(r)-len(misses),"exact release matches")


if __name__=="__main__":
    main()
