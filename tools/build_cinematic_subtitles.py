"""Reconstruct Chinese cutscene subtitle textures; preserve all original sequences."""
import argparse
from html import escape
import json
from pathlib import Path
import re
import struct
import subprocess

from edit_kendo_caption import digest
from adt_codec import decode
from encode_adt import encode

ROOT=Path(__file__).resolve().parents[1]
FRAME=32832


def sheets(data, bare):
    if bare:
        if len(data)!=2*FRAME:
            raise ValueError("Invalid narration frame count")
        offset=0
    else:
        if len(data)<4 or (len(data)-4)%FRAME:
            raise ValueError("Invalid subtitle frame archive")
        n,=struct.unpack_from("<I",data)
        if n!=(len(data)-4)//FRAME or not 1<=n<=10:
            raise ValueError("Invalid subtitle frame count")
        offset=4
    return tuple((i,data[i:i+FRAME]) for i in range(offset,len(data),FRAME))


def alpha(shape,stroke):
    svg=f'<svg xmlns="http://www.w3.org/2000/svg" width="256" height="256">{shape.format(stroke=stroke)}</svg>'
    png=subprocess.run(["rsvg-convert"],input=svg.encode("utf-8"),capture_output=True,check=True).stdout
    raw=subprocess.run(["ffmpeg","-v","error","-f","image2pipe","-i","pipe:0",
                        "-frames:v","1","-f","rawvideo","-pix_fmt","rgba","pipe:1"],
                       input=png,capture_output=True,check=True).stdout
    if len(raw)!=256*256*4:
        raise ValueError("Wrong render dimensions")
    return raw[3::4]


def draw(frame, lines, left_rows=(), *, strict=True):
    if (len(frame)!=FRAME or struct.unpack_from("<III",frame)!=(16,8,44)
            or struct.unpack_from("<IHH",frame,52)[0]!=32780):
        raise ValueError("Unexpected indexed subtitle texture")
    clut=struct.unpack_from("<16H",frame,20)
    if clut[0]!=0:
        raise ValueError("Unexpected transparent color")
    original=bytes(p for b in frame[64:] for p in (b&15,b>>4))
    ranges=[]
    for y in range(0,256,16):
        visible=[x%256 for x,p in enumerate(original[y*256:(y+16)*256]) if p]
        if visible:
            ranges.append((y,min(visible),max(visible)))
    if len(lines)!=len(ranges):
        raise ValueError("Subtitle text does not match original timing rows")
    items=[]
    for text,(y,lo,hi) in zip(lines,ranges,strict=True):
        if not isinstance(text,str) or not text or len(text)>120:
            raise ValueError("Invalid caption")
        left=y in left_rows or y in (0,16) and lo<=30
        x=lo if left else (lo+hi+1)//2
        # Escape literal braces before substituting the render stroke.
        value=escape(text).replace("{","{{").replace("}","}}")
        items.append(f'<text x="{x}" y="{y+12}" text-anchor="{"start" if left else "middle"}" '
                     'font-family="Noto Sans CJK SC" font-weight="bold" font-size="12" '
                     'fill="#ffffff" stroke="#ffffff" stroke-width="{stroke}" '
                     f'paint-order="stroke fill">{value}</text>')
    ink, edge=(alpha("".join(items),k) for k in (0,.8))
    pixels=bytearray(original)
    ramp=sorted((c&31,i) for i,c in enumerate(clut) if i)
    active={r for y,_,_ in ranges for r in range(y,y+16)}
    if any(ink[j] for j in range(65536) if j//256 not in active):
        raise ValueError("Text enters unused timing rows")
    for y,lo,hi in ranges:
        emitted=[]
        for pos in range(y*256,(y+16)*256):
            a,b=ink[pos],edge[pos]
            light=round(a*24/255) if a>=23 else 2 if b>=36 else 0
            pixels[pos]=min(ramp,key=lambda v:abs(v[0]-light))[1] if light else 0
            if light:
                emitted.append(pos%256)
        if not emitted or strict and (min(emitted)<lo-3 or max(emitted)>hi+3):
            raise ValueError(f"Caption exceeds original line envelope at y={y}")
    return frame[:64]+bytes(a|(b<<4) for a,b in zip(pixels[::2],pixels[1::2],strict=True))


def compile_movie(asset,spec,*,strict=True):
    original=decode(asset)
    canvas=bytearray(original)
    parts=sheets(original,spec.get("bare",False))
    for i,((start,tex),lines) in enumerate(zip(parts,spec["pages"],strict=True)):
        left=spec.get("left_rows",{}).get(str(i),[])
        canvas[start:start+FRAME]=draw(tex,lines,left,strict=strict)
    result=encode(bytes(canvas),asset[:4])
    if decode(result)!=canvas:
        raise ValueError("Encoded texture did not round trip")
    return result


def build(stock,release,recipes,edited=False):
    outputs={}
    for name,spec in sorted(recipes.items()):
        if not re.fullmatch(r"[A-Za-z0-9_]+\.adt",name):
            raise ValueError("Unsafe cinematic resource name")
        rel="japanese/Common/Data/"+name
        src=(stock/rel).read_bytes()
        if digest(src)!=release["stock"][rel]:
            raise ValueError("Unexpected original cinematic resource")
        # The released text includes a few reviewed wider rows. Exact SHA is
        # mandatory for them; arbitrary edits use the original safe envelope.
        output=compile_movie(src,spec,strict=edited)
        exact=digest(output)==release["target"]["game/"+rel]
        outputs[rel]=(output,exact)
    return outputs


def main():
    p=argparse.ArgumentParser(description=__doc__)
    for x in ("stock","manifest","output"):
        p.add_argument(x,type=Path)
    p.add_argument("--recipe",type=Path,default=ROOT/"localization/text/cinematic-subtitles.json")
    p.add_argument("--edited",action="store_true")
    a=p.parse_args()
    s,o=a.stock.resolve(),a.output.resolve()
    if o.exists() or o.is_relative_to(s) or s.is_relative_to(o):
        p.error("Select a fresh independent destination")
    results=build(s,json.loads(a.manifest.read_text()),json.loads(a.recipe.read_text()),a.edited)
    wrong=[k for k,(_,exact) in results.items() if not exact]
    if wrong and not a.edited:
        p.error("Different from release: "+", ".join(wrong))
    o.mkdir()
    for k,(data,_) in results.items():
        file=o/k
        file.parent.mkdir(parents=True,exist_ok=True)
        file.write_bytes(data)
    print(len(results),"cinematics;",len(results)-len(wrong),"exact release matches")


if __name__=="__main__":
    main()
