from pathlib import Path
import os, subprocess, sys, re, hashlib, json, tempfile
ROOT=Path(__file__).resolve().parent
CC=Path(os.environ["MIKA_CC"])
DFP=Path(os.environ["MIKA_DFP"])
def check_hex(path):
    memory={}
    base=0
    eof=False
    for line in path.read_text('ascii').splitlines():
        if not line.startswith(':') or eof: raise ValueError('Invalid Intel HEX record')
        record=bytes.fromhex(line[1:])
        if sum(record)%256 or len(record)!=5+record[0]: raise ValueError('HEX checksum or length')
        kind=record[3]
        offset=int.from_bytes(record[1:3],'big')
        if kind==4: base=int.from_bytes(record[4:6],'big')<<16
        elif kind==0:
            for i,b in enumerate(record[4:-1]):
                a=base+offset+i
                if a in memory and memory[a]!=b: raise ValueError('Overlapping HEX records')
                memory[a]=b
        elif kind==1: eof=True
        else: raise ValueError('Unknown HEX record type')
    if not eof or 0 not in memory or 0x300007 not in memory: raise ValueError('Incomplete image')
    if not (memory[0x300007]&32): raise ValueError('Low-voltage programming is disabled')
    if (memory[0x300004]&0x60) or (memory[0x300000]&0x70): raise ValueError('Check WDT / oscillator bits')
    return memory
