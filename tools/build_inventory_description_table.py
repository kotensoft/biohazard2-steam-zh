"""Compile editable inventory descriptions against the existing stock guard table."""
import argparse
import ast
import json
from pathlib import Path
import re

from build_runtime_glyphs import cards
from audit_room_source_recovery import tokens
from edit_kendo_caption import digest

ROOT=Path(__file__).resolve().parents[1]
ASCII=' .___()_____0123456789:_,"!?_ABCDEFGHIJKLMNOPQRSTUVWXYZ[/]\\-_abcdefghijklmnopqrstuvwxyz'
LATIN={c:bytes([i]) for i,c in enumerate(ASCII)
       if c in " .-()/0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"}
LATIN.update({"&":b"\xee\x12","×":b"\xee\x1a","「":b"\x09","」":b"\x0a",
              "（":LATIN["("],"）":LATIN[")"]})


def read_guards(src):
    entries=[]
    for row in src.splitlines():
        if not row:
            continue
        if not re.fullmatch(r"[\d{}, ]+",row):
            raise ValueError("Expected plain native guard table")
        entries.append(ast.literal_eval(row.replace("{","[").replace("}","]").rstrip(",")))
    return entries


def cells(code):
    k=code+36
    return (k%18*14,k//18*14)


def regenerate(rows,guards):
    translation={int(x["item_id"],16):x for x in rows}
    banks=cards(rows)
    if len(banks)!=10:
        raise ValueError("Native Windows and Proton runtime reserve ten description banks")
    slots={}
    for i,(letters, ids) in enumerate(banks):
        mapped={c:n for c,n in zip(sorted(letters),range(0x90,0xea))}
        for n in ids:
            slots[n]=(i,mapped)
    output=[]
    if len(guards)!=len(translation):
        raise ValueError("Missing translations or stock guards")
    for old in guards:
        item,index,off,n,_bank,_pg,_,stock,_zh,_,_=old
        key=translation[item]
        raw=bytes(stock)
        if digest(raw)!=key["source_sha256"] or len(raw)!=n or index!=item+16:
            raise ValueError("Incorrect original inventory record guard")
        info=tokens(raw)
        if not info or info[1]!=n:
            raise ValueError("Unknown description control format")
        lines=iter(key["chinese_lines"].split(" / "))
        b,m=slots[item]
        codes=LATIN|{c:bytes([v]) for c,v in m.items()}
        data=[]
        starts=[0]
        row,at=0,0
        uv=[set(),set(),set()]
        for wire,ctrl in info[0]:
            text=next(lines) if any(wire) else ""
            if len(text)>13:
                raise ValueError("The text does not fit its visible inventory row")
            bits=b"".join(codes[c] for c in text)
            if len(bits)>len(wire):
                raise ValueError("The text exceeds its native byte capacity")
            if text:
                uv[row].update(cells(m[c]) for c in text if c in m)
            data.extend((bits.ljust(len(wire),b"\0"),ctrl))
            at+=len(wire)+len(ctrl)
            if ctrl[0]==0xfd:
                starts.append(at)
                row=0
            elif ctrl[0]==0xfc:
                row+=1
        if next(lines,None) is not None or at!=n or len(starts)>6 or max(map(len,uv))>64:
            raise ValueError("Inventory description layout changed")
        output.append([item,index,off,n,b,len(starts),starts,stock,list(b"".join(data)),
                      [len(g) for g in uv],[list(map(list, sorted(g))) if g else [[0,0]] for g in uv]])
    return output


def write_table(records):
    return ",\n".join(json.dumps(x,separators=(",",":")).replace("[","{").replace("]","}") for x in records)+"\n"


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("output",type=Path)
    p.add_argument("--text",default=ROOT/"localization/text/inventory-descriptions.json",type=Path)
    p.add_argument("--guard",default=ROOT/"runtime/all-desc-records.inc",type=Path)
    p.add_argument("--edited",action="store_true")
    a=p.parse_args()
    guard=read_guards(a.guard.read_text())
    after=regenerate(json.loads(a.text.read_text()),guard)
    if not a.edited and after!=guard:
        raise ValueError("Inventory descriptions differ from the checked-in runtime")
    with a.output.open("x") as f:
        f.write(write_table(after))
    print(len(after),"inventory records")


if __name__=="__main__":
    main()
