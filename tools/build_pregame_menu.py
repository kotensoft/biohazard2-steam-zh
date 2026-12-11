#!/usr/bin/env python3
"""Build translated front-end caption pixels from an untouched Steam JP atlas."""
import argparse
import hashlib
import json
import shutil
import struct
import subprocess
from html import escape
from pathlib import Path

REL = Path("japanese/Common/Data/tmoji.bin")
STOCK = "4b85d8770c7d99b2dd85db4a90f903f673a62fa0e3fb9a49acb042fba1b2f9af"
OFFSET, END, W = 544, 66080, 256
# Bounds are half-open. The last field overrides the vertical ink center for
# the unusually tall illustrated Hunk / Tofu cells; both align on one baseline.
SPRITES = (
    (88, 0, 167, 17, "前情回顾", None),
    (55, 17, 201, 29, "原版模式", None),
    (75, 29, 178, 41, "读取存档", None),
    (96, 43, 160, 56, "设置", None),
    (95, 96, 164, 109, "特别模式", None),
    (170, 96, 245, 109, "鉴赏", None),
    (48, 109, 122, 122, "普通", None),
    (143, 109, 192, 122, "简单", None),
    (107, 124, 148, 136, "返回", None),
    (63, 137, 113, 149, "困难", None),
    (147, 137, 188, 149, "返回", None),
    (74, 150, 182, 163, "开始游戏", None),
    (45, 163, 90, 191, "第四幸存者", 174),
    (144, 163, 203, 191, "豆腐", 174),
    (50, 191, 140, 203, "极限战斗", None),
    (165, 191, 206, 203, "返回", None),
    (55, 206, 201, 219, "改编模式", None),
    (96, 222, 160, 235, "结算", None),
    (63, 237, 95, 250, "等级1", None),
    (111, 237, 143, 250, "等级2", None),
    (159, 237, 191, 250, "等级3", None),
)

def sha256(data):
    return hashlib.sha256(data).hexdigest()

def run(cmd, data):
    return subprocess.run(cmd, input=data, stdout=subprocess.PIPE, check=True).stdout

def render_words(labels):
    # Rasterize all glyphs at the same large size; measure real ink before
    # fitting. This avoids shrinking long strings vertically (especially Hunk).
    if any(shutil.which(tool) is None for tool in ("rsvg-convert", "ffmpeg", "fc-match")):
        raise RuntimeError("requires rsvg-convert, ffmpeg and Fontconfig")
    face = run(["fc-match", "-f", "%{family}", "Noto Sans CJK SC:weight=bold"], b"")
    if b"Noto Sans CJK SC" not in face:
        raise RuntimeError("Noto Sans CJK SC Bold is required")
    w, lane = 420, 84
    h = lane * len(labels)
    texts = "".join(f'<text x="10" y="{i*lane+66}">{escape(label)}</text>'
                    for i, label in enumerate(labels))
    svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}">'
           '<g font-family="Noto Sans CJK SC" font-weight="bold" font-size="66" fill="white">'
           + texts + '</g></svg>')
    png = run(["rsvg-convert"], svg.encode())
    raw = run(["ffmpeg", "-v", "error", "-i", "pipe:0", "-frames:v", "1",
               "-pix_fmt", "rgba", "-f", "rawvideo", "pipe:1"], png)
    if len(raw) != w*h*4:
        raise RuntimeError("unexpected glyph raster length")
    for i in range(len(labels)):
        tile = raw[4*w*lane*i+3:4*w*lane*(i+1):4]
        pts = [(j%w, j//w) for j, a in enumerate(tile) if a >= 48]
        if not pts:
            raise RuntimeError("empty glyph raster")
        left, top = min(x for x, _ in pts), min(y for _, y in pts)
        right, bottom = max(x for x, _ in pts)+1, max(y for _, y in pts)+1
        if not (0 < left < right < w and 0 < top < bottom < lane):
            raise RuntimeError("glyph raster touches rendering guard")
        yield tile, w, left, top, right-left, bottom-top

def resample(tile, pitch, left, top, width, height, dw, dh):
    # Area averaging. Rounded source cell boundaries and uniform height keep
    # regular and selected sprites aligned while fitting the narrow atlas cells.
    for y in range(dh):
        ys = range(top + y*height//dh, top + (y+1)*height//dh)
        for x in range(dw):
            xs = range(left + x*width//dw, left + (x+1)*width//dw)
            a = sum(tile[v*pitch+u] for v in ys for u in xs) // (len(xs)*len(ys))
            yield 1 if a >= 200 else 7 if a >= 145 else 9 if a >= 96 else 12 if a >= 55 else 18 if a >= 31 else 0

def build(data):
    if sha256(data) != STOCK:
        raise ValueError("unrecognized Steam Japanese tmoji.bin; use clean original")
    if not (len(data) == 99936 and struct.unpack_from("<II", data) == (16, 9)
            and struct.unpack_from("<IHHHH", data, 532) == (65548, 768, 0, 128, 256)):
        raise ValueError("unrecognized front-end atlas shape")
    stock = data[OFFSET:END]
    px = bytearray(stock)
    masks = set()
    evidence = []
    for (x,y,r,b,label,special_y), (tile,pitch,l,t,iw,ih) in zip(SPRITES, render_words([row[4] for row in SPRITES]), strict=True):
        w,h = r-x,b-y
        dh = 11 if special_y is not None else min(10,h-2)
        dw = min(w-2, round(iw*dh/ih))
        dest_x = x + (w-dw)//2
        dest_y = y+(h-dh)//2 if special_y is None else special_y-dh//2
        if not (x < dest_x and dest_x+dw < r and y < dest_y and dest_y+dh < b):
            raise RuntimeError(f"unsafe ink box: {label}")
        for yy in range(y,b):
            for xx in range(x,r):
                j = yy*W+xx
                if j in masks:
                    raise RuntimeError("overlapping caption cells")
                masks.add(j)
                px[j] = 0
        for j, col in enumerate(resample(tile,pitch,l,t,iw,ih,dw,dh)):
            px[(dest_y+j//dw)*W + dest_x+j%dw]=col
        # Prove the old colored sprite and its trailing rows/columns were wiped.
        cell = [px[yy*W+xx] for yy in range(y,b) for xx in range(x,r)]
        if not any(cell):
            raise RuntimeError(f"empty caption: {label}")
        assert not any(px[yy*W+xx] for yy in range(y,b) for xx in range(x,r)
                       if not (dest_x <= xx < dest_x+dw and dest_y <= yy < dest_y+dh))
        evidence.append({"text": label, "cell": [x,y,r,b], "ink": [dest_x,dest_y,dw,dh]})
    assert all(px[j] == a for j,a in enumerate(stock) if j not in masks)
    result = data[:OFFSET]+px+data[END:]
    assert result[:OFFSET] == data[:OFFSET] and result[END:] == data[END:]
    assert px[61*W:94*W] == stock[61*W:94*W]
    assert len(result) == len(data)
    return result, evidence

def preview(data):
    pal = struct.unpack_from("<256H",data,20)
    pixels = b"".join(bytes((((pal[i]>>s)&31)*255//31 for s in (0,5,10)))
                      for i in data[OFFSET:END])
    return run(["ffmpeg","-v","error","-f","rawvideo","-pixel_format","rgb24",
                "-video_size","256x256","-i","pipe:0","-frames:v","1",
                "-vf","scale=768:768:flags=neighbor","-f","image2pipe","-c:v","png","pipe:1"],pixels)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("game",type=Path,help="original Steam game root; read-only")
    p.add_argument("out",type=Path,help="new, independent output directory")
    a=p.parse_args()
    game=a.game.resolve(strict=True)
    out=a.out.resolve()
    if out.is_relative_to(game) or out.exists():
        p.error("output must be new and outside the game root")
    raw=(game/REL).read_bytes()
    result, info=build(raw)
    atlas=preview(result)
    (out/REL).parent.mkdir(parents=True)
    (out/REL).write_bytes(result)
    (out/"preview.png").write_bytes(atlas)
    (out/"manifest.json").write_text(json.dumps(
        {"path":REL.as_posix(),"original":sha256(raw),"patched":sha256(result),
         "changed":sum(a != b for a,b in zip(raw,result)),"captions":info},
        ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
    print(f"{len(info)} captions; {sha256(result)}")

if __name__ == "__main__":
    main()
