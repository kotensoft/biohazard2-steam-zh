#!/usr/bin/env python3
"""Localize Gallery banners and sidebar states using stock Steam JP inputs."""
import argparse
from collections import Counter
import json
from pathlib import Path

from build_pregame_menu import preview, render_words, resample, sha256, W
from build_pregame_extra import immutable, unpack

TITLE = (
    ("TITLE1.dat","37a748f7be6fd4a9ffa45b73f0b97517294b656e0f1517975d41204f5a29b316",
     (143,32,256,103),0,18,320,34,60),
    ("Title2.dat","6051761f29efe65568941c93c8eef8341b354a27de9b5486bf6cae11ae774f0a",
     (0,30,241,103),256,18,320,34,60),
    ("top32_1.dat","61432e9476622ffba58d3312e12137055db8f8adc31aa0427e53782f66d959e7",
     (70,15,251,52),0,9,160,17,30),
)
SIDEBAR = (
    ("LEFT02.dat", "ab0dfc00c26b9f46fadee3816825159a41b48aadd65daabff0823db87e5f37d7"),
    ("3DLEFT2.dat", "57cf52f0c24432e81d95e2cbfeaf13fb5b40fb40f663c3c9ba356c6a51ab91c6"),
    ("LEFT3224.dat", "e52a39ed848c8918fdb273004ba8488c18e9edc383803dcda1d5fa0d46bf0dbd"),
)

MOVIE = (
    ("movie32.dat","95cb596a17038a3666762b6cdc7a698cf1f9f22ef416a4e9d436bcd5dc453d20",
     ((40,47,30),(47,55,70),(55,62,41),(62,69,64),(69,76,45),(76,83,27)),(1,19,51,65)),
    ("movie64.dat","598c6e18719ad2c72d446bac1a869700653abb61d37c6f739ea1a69eff4d659e",
     ((80,94,59),(94,108,139),(108,122,81),(122,136,128),(136,150,90),(151,163,48)),(1,20,32,82)),
)

def rgb(p):
    return tuple((p >> s) & 31 for s in (0,5,10))

def nearest(pal, pool, target):
    return min(pool, key=lambda i: sum((a-b)**2 for a,b in zip(pal[i],target)))

def orange(col):
    r,g,b=col
    return r>=8 and 100*r>148*g and 100*r>160*b

def headline(raw, recipe, glyph):
    _,digest,region,xoff,period,cx,ty,dh=recipe
    old,palette=unpack(raw,digest)
    pal=tuple(map(rgb,palette))
    x0,y0,x1,y1=region
    p=bytearray(old)
    pool=sorted({old[j] for y in range(y0,y1) for j in range(y*W+x0,y*W+x1)
                 if orange(pal[old[j]])})
    assert len(pool)>=10
    dw=round(glyph[-2]*dh/glyph[-1])
    tx=cx-dw//2
    vals=tuple(resample(*glyph,dw,dh))
    def a(wx,y):
        return vals[(y-ty)*dw+wx-tx] if tx<=wx<tx+dw and ty<=y<ty+dh else 0
    # Copy from corresponding clean tile phase of original grid, per column.
    # Paint both standard halves from the same text geometry, never as two labels.
    for y in range(y0,y1):
        sy=1+(y-1)%period
        assert sy<y0
        for x in range(x0,x1):
            at=y*W+x
            bg=old[sy*W+x]
            assert not orange(pal[bg])
            p[at]=bg
            wx=x+xoff
            q=a(wx,y)
            if not q and a(wx-1,y-2):
                p[at]=nearest(pal,pool,(10,3,2))
            if q:
                edge=not a(wx,y-1) or not a(wx-1,y)
                grit=1 if ((wx*23+y*13+wx*y*7)%13 in (0,5)) else 0
                fade=(y-ty)/dh
                rel={1:0,7:-1,9:-3,12:-6,18:-9}[q]
                p[at]=nearest(pal,pool,(round(27-6*fade+2*edge-2*grit+rel),
                                         round(11-3*fade+2*edge-grit+rel/3),
                                         round(6-2*fade+edge-grit+rel/4)))
    return immutable(raw,p,[region]), [{"text":"资料画廊","cell":region,
                                          "joined_ink":[tx,ty,dw,dh]}]

def sidebar(raw, name, digest):
    old,palette=unpack(raw,digest)
    pal=tuple(map(rgb,palette))
    p=bytearray(old)
    small="3224" in name
    order=["下一项","上一项","回首页","去影片"]
    if name=="3DLEFT2.dat": order[2:]=reversed(order[2:])
    if small:
        order=["详情"]+order
        entries=[(24,y,60,y+9,s,7,"dark") for y,s in zip((133,159,174,189,204),order,strict=True)]
        entries += [(92,y,127,y+11,s,8,"light") for y,s in zip((0,13,26,39,52),order,strict=True)]
        entries += [(5,219,68,238,"资料画廊",13,"title")]
    else:
        entries=[(46,y,115,y+19,s,14,"dark") for y,s in zip((31,66,103,138),order,strict=True)]
        entries += [(184,y,253,y+21,s,15,"light") for y,s in zip((0,24,50,76),order,strict=True)]
        entries += [(12,188,134,216,"资料画廊",22,"title")]
    colors={k:[nearest(pal,range(1,256),tint) for tint in tints] for k,tints in {
        "dark":((22,22,21),(17,17,16),(13,13,12)),
        "light":((31,31,30),(24,24,22),(18,18,16)),
        "title":((26,11,6),(21,8,4),(15,6,3)),
    }.items()}
    regions=[]; metrics=[]
    for (l,t,r,b,label,h,kind),mask in zip(entries,render_words([e[4] for e in entries]),strict=True):
        cells=(l,t,r,b);regions.append(cells)
        w=min(r-l-2,round(mask[-2]*h/mask[-1]))
        tx,ty=l+(r-l-w)//2,t+(b-t-h)//2
        def is_ink(q):
            rr,g,bb=q
            return rr>=3 and rr>1.65*g and rr>1.7*bb and g>=bb if kind=="title" \
                else bb>=11 and rr-bb<=4 and rr-g<=2
        for y in range(t,b):
            for x in range(l,r):
                j=y*W+x
                if not is_ink(pal[old[j]]): continue
                if kind=="title":
                    p[j]=old[(y-(26 if small else 29))*W+x]
                    continue
                # Use nearby untouched stone pixels with matching luminance
                # for erased English ink; button rim and arrow are out of bounds.
                bg=[]
                for dy in (0,-1,1,-2,2,-3,3):
                    for dx in (-5,5,-3,3,-2,2):
                        xx,yy=x+dx,y+dy
                        if l<=xx<r and t<=yy<b:
                            c=old[yy*W+xx]
                            if 5<=pal[c][0]<=17 and not is_ink(pal[c]): bg.append(c)
                p[j]=bg[(x*13+y*5)%len(bg)] if bg else nearest(pal,range(1,256),(9,8,7))
        assert kind=="title" or not any(is_ink(pal[p[y*W+x]]) and is_ink(pal[old[y*W+x]])
            for y in range(t,b) for x in range(l,r))
        for j,q in enumerate(resample(*mask,w,h)):
            if q:
                p[(ty+j//w)*W+tx+j%w]=colors[kind][0 if q in (1,7) else 1 if q==9 else 2]
        metrics.append({"text":label,"cell":cells,"ink":[tx,ty,w,h],"state":kind})
    return immutable(raw,p,regions),metrics


def movie(raw,digest,bounds,palette):
    old,_=unpack(raw,digest)
    p=bytearray(old)
    labels=("影片","设定草图","回首页","插画","三维模型","播放")
    cells=[]; metadata=[]
    for (y0,y1,width),word,glyph in zip(bounds,labels,render_words(labels),strict=True):
        cell=(0,y0,width,y1)
        cells.append(cell)
        for y in range(y0,y1):
            assert not any(old[y*W+width:(y+1)*W])
            p[y*W:y*W+width]=bytes(width)
        h=y1-y0-1
        w=min(width-2,round(glyph[-2]*h/glyph[-1]))
        tx,ty=(width-w)//2,y0
        for j,q in enumerate(resample(*glyph,w,h)):
            if q:p[(ty+j//w)*W+tx+j%w]=palette[0 if q in (1,7) else 1 if q==9 else 2 if q==12 else 3]
        metadata.append({"text":word,"cell":cell,"ink":[tx,ty,w,h]})
    return immutable(raw,p,cells),metadata

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("game",type=Path)
    ap.add_argument("out",type=Path)
    a=ap.parse_args()
    game=a.game.resolve(strict=True); out=a.out.resolve()
    if out.is_relative_to(game) or out.exists(): ap.error("new directory outside original game required")
    glyph=next(render_words(("资料画廊",)))
    out_assets=[]
    for spec in TITLE:
        rel=Path("japanese/Gallery")/spec[0]
        new,meta=headline((game/rel).read_bytes(),spec,glyph)
        out_assets.append((rel,spec[1],new,meta))
    for name,digest in SIDEBAR:
        rel=Path("japanese/Gallery")/name
        new,meta=sidebar((game/rel).read_bytes(),name,digest)
        out_assets.append((rel,digest,new,meta))
    for name,digest,bounds,shade in MOVIE:
        rel=Path("japanese/Gallery")/name
        new,meta=movie((game/rel).read_bytes(),digest,bounds,shade)
        out_assets.append((rel,digest,new,meta))
    manifest=[]
    for rel,digest,new,meta in out_assets:
        path=out/rel;path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(new)
        (out/(path.name+".png")).write_bytes(preview(new))
        manifest.append({"path":rel.as_posix(),"original":digest,"patched":sha256(new),"regions":meta})
    (out/"gallery-manifest.json").write_text(json.dumps(manifest,ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
    print(f"{len(manifest)} Gallery header/sidebar textures verified")

if __name__=="__main__":
    main()
