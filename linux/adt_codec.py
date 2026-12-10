"""Read RE2 PC ADT assets and encode replacements in independent preview only.

Format reference: Patrice Mandin's RE2 PC ADT documentation.
https://github.com/pmandin/reevengi-tools/wiki/.ADT-(Resident-Evil-2-PC)
"""
from collections import Counter
from itertools import accumulate
from pathlib import Path

class Reader:
    def __init__(self, payload):
        self.data, self.pos = payload, 0

    def get(self, n=1):
        if self.pos + n > 8 * len(self.data):
            raise ValueError("truncated ADT")
        value = 0
        for _ in range(n):
            value = (value << 1) | ((self.data[self.pos//8] >> (7-self.pos%8)) & 1)
            self.pos += 1
        return value

    def gamma(self):
        n = 0
        while not self.get():
            n += 1
            if n > 16: raise ValueError("invalid gamma code")
        return (1 << n) | self.get(n)

def table(lengths):
    freq = Counter(lengths)
    code, lookup = 0, {}
    for n in range(1,17):
        code = (code + (freq[n-1] if n>1 else 0)) << 1
        for sym, k in enumerate(lengths):
            if k == n:
                key = (n, code + sum(1 for m in lengths[:sym] if m==n))
                if key[1] >= 1<<n: raise ValueError("overfull Huffman table")
                lookup[key] = sym
    return lookup

def symbol(reader, lookup):
    val = 0
    for n in range(1,17):
        val=(val<<1)|reader.get()
        if (n,val) in lookup: return lookup[n,val]
    raise ValueError("unknown Huffman code")

def small(reader):
    previous=0
    lengths=[]
    for _ in range(16):
        if reader.get(): previous ^= reader.gamma()
        if not 0 <= previous <= 16: raise ValueError("invalid code length")
        lengths.append(previous)
    return table(lengths)

def decode(src, limit=2*1024*1024):
    if len(src)<6: raise ValueError("short ADT")
    rd=Reader(src[4:])
    out=bytearray()
    while (count:=rd.get(8)|(rd.get(8)<<8)):
        aux=small(rd)
        active=rd.get()
        lens=[]
        current=0
        while len(lens)<512:
            length=rd.gamma()
            if length>512-len(lens): raise ValueError("oversized length run")
            for _ in range(length):
                if active: current ^= symbol(rd,aux)
                if current>16: raise ValueError("invalid delta")
                lens.append(current)
            active ^= 1
        main=table(lens)
        dist=small(rd)
        for _ in range(count):
            s=symbol(rd,main)
            if s<256:
                out.append(s)
            else:
                d=symbol(rd,dist)
                back=1 if d==0 else 1+(1<<(d-1))+rd.get(d-1)
                if back>16384: raise ValueError("invalid history address")
                for _ in range(s-253):
                    out.append(out[-back] if len(out)>=back else 0)
            if len(out)>limit: raise ValueError("ADT output exceeds bound")
    return bytes(out)

