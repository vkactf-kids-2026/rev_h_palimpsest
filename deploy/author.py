#!/usr/bin/env python3
"""Organizer only: assemble a reversible register machine into linked ink pages."""
from pathlib import Path
import random
import struct

ROOT=Path(__file__).resolve().parents[1]
FLAG='vka{1nk_r3m3mb3r5_34ch_3d17_8c2}'
MASK=0xffffffff
MOV,ADD,XOR,ROL,MULI,ADDI,XORI,SWAP,NOT,BSWAP,LOADI,SUB,ROR,MULR,NOP,HALT=range(16)

def xs(x):
    x^=(x<<13)&MASK
    x^=x>>17
    return (x^(x<<5))&MASK

def rol(x,r):
    r&=31
    return ((x<<r)|(x>>((32-r)&31)))&MASK

def checksum(data):
    h=0x811c9dc5
    for b in data:
        h=((h^b)*0x01000193)&MASK
    return h

def execute(program,flag):
    regs=list(struct.unpack('<8I',flag))+[0]*8
    for op,d,s,r,k in program:
        if op==MOV: regs[d]=regs[s]
        elif op==ADD: regs[d]=(regs[d]+regs[s])&MASK
        elif op==XOR: regs[d]^=regs[s]
        elif op==ROL: regs[d]=rol(regs[d],r)
        elif op==MULI: regs[d]=(regs[d]*k)&MASK
        elif op==ADDI: regs[d]=(regs[d]+k)&MASK
        elif op==XORI: regs[d]^=k
        elif op==SWAP: regs[d],regs[s]=regs[s],regs[d]
        elif op==NOT: regs[d]^=MASK
        elif op==BSWAP: regs[d]=int.from_bytes(regs[d].to_bytes(4,'little'),'big')
        elif op==LOADI: regs[d]=k
        elif op==SUB: regs[d]=(regs[d]-regs[s])&MASK
        elif op==ROR: regs[d]=rol(regs[d],-r)
        elif op==MULR: regs[d]=(regs[d]*regs[s])&MASK
        elif op==NOP: pass
        elif op==HALT: break
        else: raise ValueError('opcode')
    return struct.pack('<8I',*regs[:8])

def make_program(rng):
    p=[]
    def emit(op,d=0,s=0,r=0,k=0):
        p.append((op,d,s,r,k))
    for reg in range(12,16):
        emit(LOADI,reg,k=rng.getrandbits(32))
    for round_no in range(64):
        # Four distinct live registers: none of F's inputs changes during this round.
        a,b,c,d=rng.sample(range(8),4)
        rb,ra=rng.randrange(1,32),rng.randrange(1,32)
        odd,k,xk=rng.getrandbits(32)|1,rng.getrandbits(32),rng.getrandbits(32)
        emit(MOV,8,b)
        emit(ROL,8,r=rb)
        emit(MOV,9,c)
        emit(MULI,9,k=odd)
        emit(XOR,8,9)
        emit(ADDI,8,k=k)
        emit(XOR,8,d)
        emit(ADD,a,8)
        emit(ROL,a,r=ra)
        emit(XORI,a,k=xk)
        # Independent scratch arithmetic makes a raw reverse instruction walk invalid.
        emit((SUB,ROR,MULR,NOP)[round_no%4],12+round_no%4,12+(round_no+1)%4,
             rng.randrange(1,32))
        if round_no%3==0:
            u,v=rng.sample(range(8),2)
            emit(SWAP,u,v)
        if round_no%5==0:
            emit(BSWAP,rng.randrange(8))
        if round_no%7==0:
            emit(NOT,rng.randrange(8))
    emit(HALT)
    return p

def main():
    flag=FLAG.encode('ascii')
    assert len(flag)==32, f'hard flag must contain exactly 32 ASCII bytes, got {len(flag)}'
    rng=random.Random(0x50414c4d)
    program=make_program(rng)
    banks=[]
    for _ in range(4):
        bank=list(range(16)); rng.shuffle(bank); banks.append(bank)
    pages=(len(program)+15)//16
    order=list(range(pages)); rng.shuffle(order)
    seed,salt=0x71c6a20d,0x86de49b3
    out=bytearray(struct.pack('<4sBBBBIIII',b'PLM3',1,16,16,pages,len(program),order[0],seed,salt))
    out.extend(bytes(v for bank in banks for v in bank))
    records=[None]*pages
    ink=seed
    for page_no,physical in enumerate(order):
        chunk=program[page_no*16:(page_no+1)*16]
        padded=chunk+[(NOP,0,0,0,0)]*(16-len(chunk))
        plain=bytearray()
        for j,(op,d,s,r,k) in enumerate(padded):
            ordinal=page_no*16+j
            bank=(ordinal//16+(ink&3))&3
            plain.extend(struct.pack('<4BI',banks[bank].index(op),d^((ink>>8)&15),
                                     s^((ink>>12)&15),r^((ink>>16)&31),k^rol(ink,ordinal&31)))
        nonce=rng.getrandbits(32)
        digest=checksum(plain)
        key=ink^nonce^((physical*0x9e3779b9)&MASK)
        encoded=bytearray()
        for j,b in enumerate(plain):
            key=xs(key)
            encoded.append(b^(key&255))
            key=(key+b+17*j)&MASK
        following=order[page_no+1] if page_no+1<pages else MASK
        records[physical]=struct.pack('<4I',following,len(chunk),nonce,digest)+encoded
        ink=(rol(ink^digest^nonce,7)+0x6d2b79f5)&MASK
    for record in records:
        out.extend(record)
    target=execute(program,flag)
    key=ink^salt
    for b in target:
        key=xs(key)
        out.append(b^(key&255))
    (ROOT/'give/classroom.palm').write_bytes(out)
    print(f'Wrote classroom.palm: {pages} pages, {len(program)} instructions')

if __name__=='__main__':
    main()
