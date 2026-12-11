"""Deterministic, fixed-Huffman ADT writer used by the localization authoring tools."""


class Writer:
    def __init__(self):
        self.output=bytearray()
        self.bits=self.acc=0

    def put(self,n,x):
        if not 0 <= x < 1<<n:
            raise ValueError("Bit field overflow")
        self.acc=(self.acc<<n)|x
        self.bits+=n
        while self.bits>=8:
            self.bits-=8
            self.output.append(self.acc>>self.bits)
            self.acc &= (1<<self.bits)-1

    def gamma(self,x):
        self.put(2*x.bit_length()-1,x)

    def u16(self,x):
        self.put(8,x&255)
        self.put(8,x>>8)

    def finish(self):
        self.put((-self.bits)%8,0)
        return bytes(self.output)


def encode(src, header):
    if len(header)!=4 or not 0 < len(src) <= 2*1024*1024:
        raise ValueError("Unsupported ADT length")
    w=Writer()
    pos=0
    recent={}
    tokens=[]
    while pos < len(src):
        key=src[pos:pos+3]
        old=recent.get(key,-16385)
        distance=pos-old
        n=0
        if len(key)==3 and distance<=16384:
            n=3
            cap=min(258,len(src)-pos)
            while n<cap and src[pos+n]==src[old+n]:
                n+=1
        if n>=4:
            tokens.append((n+253,distance))
        else:
            n=1
            tokens.append((src[pos],0))
        for i in range(pos,pos+n):
            recent[src[i:i+3]]=i
        pos+=n

    def fixed_small():
        w.put(1,1)
        w.gamma(4)
        w.put(15,0)

    for start in range(0,len(tokens),65535):
        block=tokens[start:start+65535]
        w.u16(len(block))
        fixed_small()
        w.put(1,1)
        w.gamma(1)
        w.put(4,9)
        w.gamma(511)
        fixed_small()
        for sym,back in block:
            w.put(9,sym)
            if back:
                d=(back-1).bit_length()
                w.put(4,d)
                if d:
                    w.put(d-1,(back-1)^(1<<(d-1)))
    w.u16(0)
    return header+w.finish()
