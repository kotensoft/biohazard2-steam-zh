"""Build verified room message sections using only original rooms and editable text."""
import argparse
import json
from pathlib import Path
import re
import struct

from audit_room_source_recovery import slots, tokens
from edit_kendo_caption import digest, material

PATH = r"japanese/Pl[01]/Rdt/ROOM[1-7A-G][0-9A-F]{3}\.RDT"


def bounds(data, section):
    p = struct.unpack_from("<23I", data, 8)
    start = p[section]
    end = min((pos for pos in p if start < pos <= len(data)), default=len(data))
    if not 100 <= start < end:
        raise ValueError("Missing native message section")
    return start, end


def codewords(wire):
    i = 0
    while i < len(wire):
        n = 2 if wire[i] >= 0xee else 1
        word = wire[i:i+n]
        if (len(word)!=n or word[0]>0xf0):
            raise ValueError("Invalid glyph code")
        yield word
        i += n


def geometry(original, delta, words):
    """Only the witnessed in-order expansion of the Japanese message table."""
    head = struct.unpack_from("<23I",original,8)
    start,end=bounds(original,13)
    if not isinstance(delta,int) or delta<=0 or delta>32768 or delta%4:
        raise ValueError("Unwitnessed section relocation")
    table_a,table_b=bounds(original,10)
    if table_b>start or (table_b-table_a)%4 or sorted(set(words))!=words:
        raise ValueError("Invalid relocation pointer table")
    for pos in words:
        if not table_a<=pos<=table_b-4 or (pos-table_a)%4:
            raise ValueError("Relocation can only correct original section 10 pointers")
        old=struct.unpack_from("<I",original,pos)[0]
        if not end<=old<len(original):
            raise ValueError("Relocation target is out of bounds")
    final=tuple(p+delta if p>=end else p for p in head)
    return end,final


def witness_relocation(stock,target):
    delta=len(target)-len(stock)
    if stock[:8]!=target[:8]:
        return None
    try:
        start,end=bounds(stock,13)
        pa,pb=bounds(stock,10)
        if pb>start or target[end+delta:]!=stock[end:]:
            return None
        words=[i for i in range(pa,pb,4) if stock[i:i+4]!=target[i:i+4]]
        _, offsets=geometry(stock,delta,words)
        if struct.unpack_from("<23I",target,8)!=offsets:
            return None
        unchanged=bytearray(target[:start])
        unchanged[8:100]=stock[8:100]
        for i in words:
            old=struct.unpack_from("<I",stock,i)[0]
            if struct.unpack_from("<I",target,i)[0]!=old+delta:
                return None
            unchanged[i:i+4]=stock[i:i+4]
        if unchanged!=stock[:start]:
            return None
        return {"delta":delta,"words":words}
    except (ValueError,struct.error):
        return None


def repad(item,size):
    if len(item)==size:
        return item
    parsed=tokens(item)
    if not parsed:
        raise ValueError("Cannot repad an unparsed slot")
    fence=parsed[1]
    tail=item[fence:]
    if any(tail) or size<fence:
        raise ValueError("Unknown untouched message layout change")
    return item[:fence].ljust(size,b"\0")


def verified_word(ch, value):
    b=bytes.fromhex(value)
    if not (len(ch)==1 or ch in ("S.","T.","A.","R.")) or len(tuple(codewords(b)))!=1 or (b==b"\0")!=(ch==" "):
        raise ValueError("Invalid character or code")
    return b


def write_span(text, code, slot_alts):
    i=0
    while i<len(text):
        hold=slot_alts.get(str(i))
        if hold and text.startswith(hold[0],i):
            yield verified_word(*hold)
            i+=len(hold[0])
        elif text[i] in code:
            yield code[text[i]]
            i+=1
        else:
            raise ValueError("Missing verified glyph code")


def build_room(original, recipe):
    if digest(original) != recipe["original_sha256"]:
        raise ValueError("Wrong stock room")
    code = {}
    for ch, v in recipe["glyph_codes"].items():
        code[ch]=verified_word(ch,v)
    move=recipe.get("relocation")
    if move:
        _,offsets=geometry(original,move["delta"],move["words"])
        if "13" not in recipe["sections"]:
            raise ValueError("Missing relocated message section")
    output = bytearray(original)
    written = set()
    replacement=[]
    for k, record in recipe["sections"].items():
        index = int(k)
        if index not in (13,14):
            raise ValueError("Not a message table")
        start, end = bounds(original,index)
        if start in written:
            raise ValueError("Aliased section")
        written.add(start)
        source = slots(original,index)
        if not source or len(source)!=len(record["lengths"]):
            raise ValueError("Invalid pointer count")
        # Original must not alias individual slots. Ignore no header padding.
        delta = len(source)*2
        if sum(map(len,source))+delta != end-start:
            raise ValueError("Aliased slots or unknown header")
        changes = {int(i): text for i,text in record["text"].items()}
        if changes.keys()-set(range(len(source))):
            raise ValueError("Unknown caption slot")
        new = []
        for n,(item,size) in enumerate(zip(source,record["lengths"],strict=True)):
            if not isinstance(size,int) or not 1 <= size <= 65535:
                raise ValueError("Invalid slot capacity")
            if n not in changes:
                new.append(repad(item,size))
                continue
            raw = tokens(item)
            text = changes[n]
            if raw is None or len(text)!=len(raw[0]) or not isinstance(text,list):
                raise ValueError("Invalid caption layout")
            aliases=record.get("aliases",{}).get(str(n),{})
            body = b"".join(b"".join(write_span(line,code,aliases.get(str(j),{})))+op
                            for j,(line,(_,op)) in enumerate(zip(text,raw[0],strict=True)))
            # Non-text data sharing a room section stays right-aligned and unchanged.
            tail = item[raw[1]:].lstrip(b"\0")
            layout=record.get("tail_layout",{}).get(str(n))
            if layout is None:
                pad_before=size-len(body)-len(tail)
                pad_after=0
            else:
                tail=tail.rstrip(b"\0")
                pad_before,pad_after=layout
                if not tail or pad_before+pad_after+len(tail)+len(body)!=size:
                    raise ValueError("Tail geometry changed")
            if not 0<=pad_before<=size or not 0<=pad_after<=size:
                raise ValueError("Caption exceeds verified slot capacity")
            new.append(body+bytes(pad_before)+tail+bytes(pad_after))
        pointers = []
        for item in new:
            pointers.append(delta)
            delta += len(item)
        if delta != end-start+(move["delta"] if index==13 and move else 0) or pointers[-1]>65535:
            raise ValueError("Message section size changed")
        replacement.append((start,end,struct.pack("<"+"H"*len(pointers),*pointers)+b"".join(new)))
    for start,end,payload in sorted(replacement,reverse=True):
        output[start:end]=payload
    if move:
        struct.pack_into("<23I",output,8,*offsets)
        for i in move["words"]:
            val=struct.unpack_from("<I",original,i)[0]
            struct.pack_into("<I",output,i,val+move["delta"])
    return bytes(output)


def extract_room(stock, target, rows):
    """Extract data only if rebuilding from stock alone gives the exact pinned RDT."""
    move=None
    if len(stock)!=len(target) or stock[:100]!=target[:100]:
        move=witness_relocation(stock,target)
        if move is None:
            return None
    grouped = {(r["section"],r["slot"]):r for r in rows}
    code, sections = {}, {}
    for section in (13,14):
        a,b = slots(stock,section),slots(target,section)
        if a==b:
            continue
        if len(a)!=len(b) or not a:
            return None
        changes, aliases, tails = {}, {}, {}
        for i,(old,new) in enumerate(zip(a,b,strict=True)):
            try:
                if repad(old,len(new))==new:
                    continue
            except ValueError:
                pass
            match = grouped.get((section,i))
            if not match or digest(old)!=match["stock_slot_sha256"] or digest(new)!=match["target_slot_sha256"]:
                return None
            nat,cur = tokens(old),tokens(new)
            if nat is None or cur is None or [op for _,op in nat[0]]!=[op for _,op in cur[0]]:
                return None
            for line,(text,(wire,_)) in enumerate(zip(match.get("ligatures",match["zh_spans"]),cur[0],strict=True)):
                words = list(codewords(wire))
                if len(words)!=len(text) or "".join(text)!=match["zh_spans"][line]:
                    return None
                j=0
                for c,w in zip(text,words,strict=True):
                    if code.setdefault(c,w.hex())!=w.hex() or len(c)>1:
                        aliases.setdefault(str(i),{}).setdefault(str(line),{})[str(j)]=[c,w.hex()]
                    j+=len(c)
            dst_tail=new[cur[1]:]
            src_tail=old[nat[1]:]
            data=src_tail.strip(b"\0")
            if data and dst_tail.lstrip(b"\0")!=src_tail.lstrip(b"\0") and dst_tail.strip(b"\0")==data:
                tails[str(i)]=[len(dst_tail)-len(dst_tail.lstrip(b"\0")),
                               len(dst_tail)-len(dst_tail.rstrip(b"\0"))]
            changes[str(i)] = match["zh_spans"]
        sections[str(section)] = {"lengths":[len(row) for row in b],"text":changes}
        if aliases:
            sections[str(section)]["aliases"]=aliases
        if tails:
            sections[str(section)]["tail_layout"]=tails
    r = {"original_sha256":digest(stock),"release_sha256":digest(target),
         "glyph_codes":code,"sections":sections}
    if move:
        r["relocation"]=move
    try:
        return r if sections and build_room(stock,r)==target else None
    except (ValueError,struct.error):
        return None


def extract(original, base, audit):
    manifest = json.loads((base/"manifest.json").read_text())
    candidates = json.loads(audit.read_text())["candidate_spans"]
    result = {}
    for rel, match in sorted(candidates.items()):
        if not re.fullmatch(PATH,rel):
            raise ValueError("Unsupported RDT")
        clean = (original/rel).read_bytes()
        want = material(original,base,manifest,rel,manifest["target"]["game/"+rel])
        room = extract_room(clean,want,match)
        if room:
            result[rel] = room
    return result


def main():
    cmd = argparse.ArgumentParser(description=__doc__)
    sub = cmd.add_subparsers(dest="command",required=True)
    q = sub.add_parser("extract")
    for x in ("stock","base","audit","output"):
        q.add_argument(x,type=Path)
    q = sub.add_parser("build")
    for x in ("stock","recipe","output"):
        q.add_argument(x,type=Path)
    q.add_argument("--edited",action="store_true",help="Allow newly authored output not matching release digest")
    a = cmd.parse_args()
    source, output = a.stock.resolve(),a.output.resolve()
    if output.exists() or output.is_relative_to(source) or source.is_relative_to(output):
        cmd.error("Select a new independent destination")
    if a.command=="extract":
        if output.is_relative_to(a.base.resolve()):
            cmd.error("Cannot write inside the pinned patch")
        results = extract(source,a.base.resolve(),a.audit)
        with output.open("x",encoding="utf-8") as w:
            json.dump(results,w,sort_keys=True,indent=2,ensure_ascii=False)
            w.write("\n")
        print(len(results),"fully reconstructed room files;",
              sum(len(s["text"]) for room in results.values() for s in room["sections"].values()),"editable captions")
        return
    results = {}
    for path,recipe in json.loads(a.recipe.read_text()).items():
        if not re.fullmatch(PATH,path):
            raise ValueError("Unsupported RDT")
        data = build_room((source/path).read_bytes(),recipe)
        if not a.edited and digest(data)!=recipe["release_sha256"]:
            raise ValueError("Rebuild does not match the released room")
        results[path] = data
    output.mkdir()
    for path, data in results.items():
        target = output/path
        target.parent.mkdir(parents=True,exist_ok=True)
        target.write_bytes(data)
    print(len(results),"rebuilt room files")


if __name__=="__main__":
    main()
