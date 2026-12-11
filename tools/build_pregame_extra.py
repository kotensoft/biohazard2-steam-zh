#!/usr/bin/env python3
"""Build pre-play Gallery caption and Hunk/Tofu splash textures only."""
import argparse
import json
import struct
from pathlib import Path

from build_pregame_menu import END, OFFSET, W, preview, render_words, resample, sha256

GALLERY = ("设定草图", "影片", "插画", "三维模型", "取消", "返回")
SPECS = (
    ("Gallery/Moji.dat", "ee6b08e78c345d29a1825afc5a8ae9559848387211f203a42509ae13ecb7795c",
     22, (245,106,226,161,84,77)),
    ("Gallery/MOJI3224.dat", "661c1a226b793d16e6ca19b9f5de982e76f348e80bf544f26cd39fb231ca526f",
     11, (125,56,117,81,44,40)),
)
LOGOS = (
    ("Common/Data/spy_logo.tim", "dde811b6a20ef0cd8486411f84a97741d451a208ec735ab48dc7ff71580db4dc",
     "第四幸存者", (210, 6, 246, 38)),
    # Keep the red handwritten 豆腐 artwork and its original romanized
    # wordmark: the final roman letter intersects a red brush stroke.
    ("Common/Data/tofulogo.tim", "537ca2aa81cd3d3e9d4ed66c22e75d03049e7964b842500d85f0aa42131f3ab8",
     "幸存者", None),
)

def unpack(raw, stock):
    if sha256(raw) != stock:
        raise ValueError("unrecognized original Japanese Steam texture")
    if not (len(raw) == END and struct.unpack_from("<II",raw) == (16,9)
            and struct.unpack_from("<IHHHH",raw,532) == (65548,0,0,128,256)):
        raise ValueError("unexpected TIM format")
    return raw[OFFSET:END], struct.unpack_from("<256H", raw, 20)

def inkstock(pix, cell):
    x,y,r,b=cell
    return {val for yy in range(y,b) for val in pix[yy*W+x:yy*W+r] if val}

def colors(pal, pool, tint):
    def rgb(i): return tuple((pal[i]>>s)&31 for s in (0,5,10))
    def closest(factor):
        return min(sorted(pool),key=lambda i: sum((a-b*factor)**2 for a,b in zip(rgb(i),tint)))
    return dict(zip((0,18,12,9,7,1), (0,)+tuple(closest(a) for a in (.35,.47,.62,.80,1))))

def clear(pix, cell):
    x,y,r,b=cell
    for yy in range(y,b):
        pix[yy*W+x:yy*W+r]=bytes(r-x)

def immutable(raw, pix, cells):
    old=raw[OFFSET:END]
    assert all(pix[i] == val for i,val in enumerate(old)
               if not any(x<=i%W<r and y<=i//W<b for x,y,r,b in cells))
    new=raw[:OFFSET]+pix+raw[END:]
    assert len(new)==len(raw) and new!=raw and new[:OFFSET]==raw[:OFFSET]
    return new

def gallery(raw, stock, step, widths):
    old,pal=unpack(raw,stock)
    p=bytearray(old)
    cells=[]; metrics=[]
    for i, (label,width,glyph) in enumerate(zip(GALLERY,widths,render_words(GALLERY),strict=True)):
        y=step*i; cell=(0,y,width,y+step)
        cells.append(cell)
        fore=colors(pal,inkstock(old,cell),(24,23,20))
        clear(p,cell)
        ih=glyph[-1]; iw=glyph[-2]
        h=step-3; w=min(width-2,round(iw*h/ih))
        tx,ty=(width-w)//2,y+1
        for j,col in enumerate(resample(*glyph,w,h)):
            p[(ty+j//w)*W+tx+j%w]=fore[col]
        assert any(inkstock(p,(tx,ty,tx+w,ty+h)))
        assert not any(p[yy*W+xx] for yy in range(y,y+step) for xx in range(width)
                       if not (tx <= xx < tx+w and ty <= yy < ty+h))
        metrics.append({"text":label,"cell":cell,"ink":[tx,ty,w,h]})
    return immutable(raw,p,cells),metrics

def logo(raw, stock, title, roman_cell):
    old,pal=unpack(raw,stock)
    cells=[(0,0,130,220)]
    p=bytearray(old)
    foreground=colors(pal,inkstock(old,cells[0]),(25,25,26))
    if roman_cell is not None:
        # The original stock's red roman suffix is disconnected from the red
        # four. Its exact cell is empty of the vertical/diagonal numeral ink.
        cells.append(roman_cell)
    for cell in cells: clear(p,cell)
    glyph=next(render_words((title,)))
    h=39
    w=min(220,round(glyph[-2]*h/glyph[-1]))
    tx,ty=(256-w)//2,(54-h)//2
    # The renderer joins two adjacent 128 x 54 quads, sourced from the
    # left half of this texture at y=38 and y=95. Render text once and split
    # it physically so even a single glyph spanning the seam stays aligned.
    for j,col in enumerate(resample(*glyph,w,h)):
        x,y=tx+j%w,ty+j//w
        p[(y+(38 if x<128 else 95))*W + x%128]=foreground[col]
    assert any(inkstock(p, (0,38,128,92))) and any(inkstock(p, (0,95,128,149)))
    return immutable(raw,p,cells), [{"text":title,"cells":cells,"ink_canvas":[tx,ty,w,h]}]

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("game",type=Path)
    ap.add_argument("out",type=Path)
    a=ap.parse_args()
    game=a.game.resolve(strict=True)
    out=a.out.resolve()
    if out.exists() or out.is_relative_to(game): ap.error("output must be new and outside original game")
    entries=[]
    for path, hash_, step, widths in SPECS:
        rel=Path("japanese")/path
        new, info=gallery((game/rel).read_bytes(), hash_, step, widths)
        entries.append((rel,hash_,new,info))
    for path, hash_, title, suffix in LOGOS:
        rel=Path("japanese")/path
        new, info=logo((game/rel).read_bytes(), hash_, title, suffix)
        entries.append((rel,hash_,new,info))
    for rel, _, raw, _ in entries:
        (out/rel).parent.mkdir(parents=True,exist_ok=True)
        (out/rel).write_bytes(raw)
        (out/(rel.name+".png")).write_bytes(preview(raw))
    (out/"extra-manifest.json").write_text(json.dumps(
        [{"path":rel.as_posix(),"original":h,"patched":sha256(raw),"captions":info}
         for rel,h,raw,info in entries],ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
    print("4 pre-play textures generated")

if __name__ == "__main__":
    main()
