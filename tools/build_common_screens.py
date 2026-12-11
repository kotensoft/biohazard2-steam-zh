"""Generate editable Chinese title-card and calibration text on stock graphics."""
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


def rgba(width,height,body):
    s=f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}">{body}</svg>'
    png=subprocess.run(["rsvg-convert"],input=s.encode(),capture_output=True,check=True).stdout
    pix=subprocess.run(["ffmpeg","-v","error","-f","image2pipe","-i","pipe:0","-frames:v","1",
                        "-f","rawvideo","-pix_fmt","rgba","pipe:1"],input=png,capture_output=True,check=True).stdout
    if len(pix)!=width*height*4:
        raise ValueError("Unexpected raster dimensions")
    return pix


def picture(b):
    magic,mode,clut=struct.unpack_from("<3I",b)
    if magic!=16 or mode not in (8,9):
        raise ValueError("Unsupported picture format")
    box=8+clut
    size,_,_,word,h=struct.unpack_from("<IHHHH",b,box)
    if box+size!=len(b) or h!=256 or word*(4 if mode==8 else 2)!=256 or size!=12+2*word*h:
        raise ValueError("Wrong image bounds")
    at=box+12
    p=b[at:]
    return at,mode,bytearray(i for x in p for i in (x&15,x>>4)) if mode==8 else bytearray(p)


def join(b,at,mode,p):
    return b[:at]+(bytes(a|z<<4 for a,z in zip(p[::2],p[1::2],strict=True)) if mode==8 else bytes(p))


def indexed_cards(b,rows,paint):
    at,mode,p=picture(b)
    rect=[]
    for y,txt in rows:
        rect.append((0,y,256,16,txt,min(13,250//len(txt)),paint))
    return rectangles(b,[(x,y,w,h,s,f,c) for x,y,w,h,s,f,c in rect])


def rectangles(b,boxes):
    at,mode,p=picture(b)
    used=set()
    for x,y,w,h,text,sz,c in boxes:
        if not 0<=x<x+w<=256 or not 0<=y<y+h<=256 or sz*len(text)>w+3:
            raise ValueError("Caption exceeds its allowed box")
        baseline=min(h-2,(h+sz*7//10)//2)
        body=(f'<text x="{w/2}" y="{baseline}" text-anchor="middle" font-family="Noto Sans CJK SC" '
              f'font-weight="500" font-size="{sz}" fill="#fff">{escape(text)}</text>')
        alpha=rgba(w,h,body)[3::4]
        for q,v in enumerate(alpha):
            dst=(y+q//w)*256+x+q%w
            if dst in used:
                raise ValueError("Overlapping caption boxes")
            used.add(dst)
            p[dst]=0 if v<44 else c[0] if v<88 else c[1] if v<128 else c[2] if v<177 else c[3] if v<225 else c[4]
            if p[dst] and q//w>=h-1:
                raise ValueError("Caption touches lower edge")
    return join(b,at,mode,p)


def extreme(b,lines):
    at,mode,p=picture(b)
    if mode!=8 or len(lines)!=11 or any(p[176*256:]):
        raise ValueError("Unexpected extreme-mode reveal grid")
    def lay(stroke):
        return "".join(f'<text x="128" y="{13+16*i}" text-anchor="middle" font-family="Noto Sans CJK SC" '
                       f'font-weight="bold" font-size="13" fill="#fff" stroke="#fff" stroke-width="{stroke}" '
                       f'paint-order="stroke fill">{escape(s)}</text>' for i,s in enumerate(lines))
    ink,edge=(rgba(256,256,lay(s))[3::4] for s in (0,1.0))
    for i in range(176*256):
        a,bg=ink[i],edge[i]
        p[i]=(7,6,5,4,3,2,2,1)[(a-1)*8//255] if a>15 else 8 if bg>32 else 0
    return join(b,at,mode,p)


def word_at(x,y):
    return 2*((256*y+x) if x<256 else 65536+128*(y%128)+64*(y//128)+x-256)


def brightness(adt,lines):
    raw=decode(adt)
    if len(raw)!=163840 or len(lines)!=3:
        raise ValueError("Unexpected brightness calibration picture")
    g=lambda x,y:struct.unpack_from("<H",raw,word_at(x,y))[0]
    if not all(g(x,y)&0x7fff==0x7fff for x in (10,308) for y in range(125,185)):
        raise ValueError("Original brightness calibration border changed")
    left,top,w,h=16,122,287,68
    body=('<g fill="white" font-family="Noto Sans CJK SC" font-size="11" font-weight="500">'
          +"".join(f'<text x="1" y="{y}">{escape(s)}</text>' for y,s in zip((16,32,56),lines,strict=True))
          +"</g>")
    ink=rgba(w,h,body)[3::4]
    bg=g(15,123)
    out=bytearray(raw)
    for i,k in enumerate(ink):
        value=bg if k<28 else min(31,max(3,1+round(k*30/255)))*0x421
        struct.pack_into("<H",out,word_at(left+i%w,top+i//w),value)
    return encode(bytes(out),adt[:4])


def ending(adt,spec):
    data=decode(adt)
    span=66080
    if len(data)!=span*4:
        raise ValueError("Unexpected ending atlas")
    p=[data[i:i+span] for i in range(0,len(data),span)]
    for frame in (1,2):
        row=spec[str(frame)]
        p[frame]=indexed_cards(p[frame],row["rows"],row["palette"])
    p[3]=role_labels(p[3],spec["3"])
    return encode(b"".join(p),adt[:4])


def role_labels(b,labels):
    return rectangles(b,[(x+14*i,y,14,14,c.strip(),11,[152,150,148,147,146])
                         for y,x,line in labels for i,c in enumerate(line)])



def warning(adt,spec,stock):
    w,h=320,240
    raw=decode(adt)
    if len(raw)!=163840 or len(spec["text"])!=2 or len(spec["stock"])<5:
        raise ValueError("Unexpected warning configuration")
    orig=struct.unpack("<81920H",raw)
    fixed=list(orig)
    official=[]
    for k,exp in sorted(spec["stock"].items()):
        if not re.fullmatch(r"(?:japanese|english|french|german|italian|spanish)/common/dat[aufgis]/gwarning\.adt",k.lower()):
            raise ValueError("Unsupported stock warning source")
        b=(stock/k).read_bytes()
        if digest(b)!=exp:
            raise ValueError("Stock warning reference changed")
        official.append(struct.unpack("<81920H",decode(b)))
    pos=lambda x,y:word_at(x,y)//2
    rgb=lambda word:tuple((word>>s)&31 for s in (0,5,10))
    def light(word):
        r,g,b=rgb(word)
        return (r*3+g*6+b)//10
    def packed(color,high):
        return high|sum(value<<(5*i) for i,value in enumerate(color))
    box={(x,y) for y in range(108,140) for x in range(48,270)}
    ink={(x,y) for x,y in box if light(orig[pos(x,y)])>=13}
    halo={(x+dx,y+dy) for x,y in ink for dx in (-1,0,1) for dy in (-1,0,1)}&box
    known={}
    for y in range(103,144):
        for x in range(46,273):
            cell=pos(x,y)
            best=min((v[cell] for v in official),key=lambda z:(light(z),sum(rgb(z))))
            if light(best)<=11:
                known[x,y]=best
    inferred=0
    for x,y in halo:
        cell=pos(x,y)
        v=known.get((x,y))
        if v is not None:
            if light(orig[cell])<=light(v)+1 and (x,y) not in ink:
                continue
        else:
            for radius in range(1,5):
                neigh=[(dx*dx+dy*dy,rgb(known[x+dx,y+dy]))
                       for dx in range(-radius,radius+1) for dy in range(-radius,radius+1)
                       if dx*dx+dy*dy and (x+dx,y+dy) in known]
                if len(neigh)>=4:
                    break
            neigh=sorted(neigh)[:6]
            weight=sum(1/d for d,_ in neigh)
            v=packed(tuple(round(sum(c[k]/d for d,c in neigh)/weight) for k in range(3)),orig[cell]&0x8000)
            inferred+=1
        fixed[cell]=v
    body="".join(f'<text x="52" y="{y}" text-anchor="start" font-family="Noto Sans CJK SC" '
                 'font-weight="bold" font-size="12" fill="#f7f7f3" stroke="#060809" '
                 f'stroke-width="0.3" paint-order="stroke fill">{escape(t)}</text>'
                 for y,t in zip((121,138),spec["text"],strict=True))
    layer=rgba(w,h,body)
    for y in range(h):
        for x in range(w):
            j=4*(y*w+x)
            a=layer[j+3]
            if not a:
                continue
            if not 40<=x<316 or not 100<=y<145:
                raise ValueError("Warning text extends outside its box")
            cell=pos(x,y)
            rgb8=[v*255//31 for v in rgb(fixed[cell])]
            out=[(b*(255-a)+c*a+127)//255 for b,c in zip(rgb8,layer[j:j+3],strict=True)]
            fixed[cell]=packed(tuple((v*31+127)//255 for v in out),fixed[cell]&0x8000)
    if inferred>=150 or sum(x!=y for x,y in zip(orig,fixed,strict=True))>=3500:
        raise ValueError("Warning render changed unexpected pixels")
    return encode(struct.pack("<81920H",*fixed),adt[:4])


def typography(x,y,size,anchor,text,stroke):
    return (f'<text x="{x}" y="{y}" text-anchor="{anchor}" font-family="Noto Sans CJK SC" '
            f'font-weight="bold" font-size="{size}" fill="#ffffff" stroke="#ffffff" '
            f'stroke-width="{stroke}" paint-order="stroke fill">{escape(text)}</text>')


def setup_controls(data, rows):
    at, mode, p=picture(data)
    if mode!=9:
        raise ValueError("Unsupported controls atlas")
    stock=p.copy()
    used=set()
    for x,y,a,b,label,anchor in rows:
        w,h=a-x,b-y
        if not 0<=x<a<=256 or not 0<=y<b<=256 or anchor not in ("start","middle"):
            raise ValueError("Invalid controls caption box")
        xx=w//2 if anchor=="middle" else 0
        sz=min(12,max(9,(w-2)//len(label)))
        ink,edge=(rgba(w,h,typography(xx,h-2,sz,anchor,label,k))[3::4] for k in (0,1.2))
        local=[]
        for i,(f,e) in enumerate(zip(ink,edge,strict=True)):
            dst=(y+i//w)*256+x+i%w
            if dst in used:
                raise ValueError("Controls sprites overlap")
            used.add(dst)
            p[dst]=2 if f>=192 else 4 if f>=96 else 6 if f>=36 else 8 if e>=60 else 0
            local.append(p[dst])
        if not any(local):
            raise ValueError("Invisible controls caption")
    # The localized release leaves the original English headings untouched.
    maintain=((58,0,126,14),(58,14,189,14),(112,35,95,14),(112,49,95,14),
              (0,140,57,14),(0,154,98,14),(0,196,187,14),(0,210,53,14),
              (54,210,70,14),(0,224,84,14),(0,238,112,14))
    for x,y,w,h in maintain:
        for j in range(y,y+h):
            i=j*256+x
            p[i:i+w]=stock[i:i+w]
    # Narrow Japanese "button" caption uses the secondary atlas raster rule.
    name=next(row[4] for row in rows if row[:4]==[226,0,256,14])
    body=(f'<text x="15.0" y="11" text-anchor="middle" font-family="Noto Sans CJK SC" '
          f'font-weight="650" font-size="12" fill="#fff">{escape(name)}</text>')
    for i,g in enumerate(rgba(30,14,body)[3::4]):
        p[i//30*256+226+i%30]=2 if g>=185 else 4 if g>=96 else 6 if g>=54 else 8 if g>=28 else 0
    return join(data,at,mode,p)


def item_commands(data,words):
    start,at,end=91552,91616,93664
    if (len(words)!=4 or any(len(w)!=2 for w in words) or len(data)!=95776 or
            digest(data[start:end])!="d1b9e5c068d2dbcf16dfdd9a4c08bf636c00f1d6381cb71cc5563a48ce2ff070"):
        raise ValueError("Unexpected original common action-label canvas")
    svg="".join(typography(x,16*k+13,13,"middle",ch,0) for k,w in enumerate(words)
                for x,ch in zip((9.5,37.5),w,strict=True))
    alpha=rgba(64,64,svg)[3::4]
    stock=bytes(v for b in data[at:end] for v in (b&15,b>>4))
    p=bytearray(stock)
    for i,a in enumerate(alpha):
        x,y=i%64,i//64
        if x>=48:
            if a:
                raise ValueError("Action label overlaps adjacent native label")
            continue
        if 0<stock[i]<14:
            p[i]=14
        if a>4:
            if not 2<=x<=46 or y%16 in (0,15):
                raise ValueError("Action label exceeds native crop")
            p[i]=(12,11,10,9,8,7,6,5)[min(7,(a-1)*8//255)]
        if y%16 in (0,15) and p[i]!=stock[i]:
            raise ValueError("Action label changed a separator")
    packed=bytes(a|b<<4 for a,b in zip(p[::2],p[1::2],strict=True))
    return data[:at]+packed+data[end:]


def main():
    g=argparse.ArgumentParser(description=__doc__)
    for x in ("stock","manifest","output"):
        g.add_argument(x,type=Path)
    g.add_argument("--recipe",type=Path,default=ROOT/"localization/text/common-screens.json")
    g.add_argument("--edited",action="store_true")
    a=g.parse_args()
    original,out=a.stock.resolve(),a.output.resolve()
    if out.exists() or out.is_relative_to(original) or original.is_relative_to(out):
        g.error("Output must be a new independent directory")
    m=json.loads(a.manifest.read_text())
    data={}
    selected=json.loads(a.recipe.read_text())
    callbacks={"OPEN05.TIM":extreme,"END19.TIM":lambda b,s:indexed_cards(b,s["rows"],s["palette"]),
                "color2.adt":brightness,"end00.adt":ending,"RES_MOJI.TIM":role_labels,
               "Gwarning.adt":lambda b,s:warning(b,s,original),"MOJI1.tim":setup_controls}
    callbacks.update({f"st{i}_jp.tim":item_commands for i in range(3)})
    wrong=[]
    for name,spec in selected.items():
        if name not in callbacks:
            g.error("Unsupported screen: "+name)
        key="japanese/Common/Data/"+name
        b=(original/key).read_bytes()
        if digest(b)!=m["stock"][key]:
            g.error("Wrong stock asset: "+name)
        recovered=callbacks[name](b,spec)
        if digest(recovered)!=m["target"]["game/"+key]:
            wrong.append(name)
        data[key]=recovered
    if wrong and not a.edited:
        g.error("Different from release: "+", ".join(wrong))
    out.mkdir()
    for key,b in data.items():
        path=out/key
        path.parent.mkdir(parents=True,exist_ok=True)
        path.write_bytes(b)
    print(len(data),"localized screens;",len(data)-len(wrong),"exact release matches")


if __name__=="__main__":
    main()
