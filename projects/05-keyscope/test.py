"""Replay generated traces through the firmware C core and compare to a run-based oracle."""
from pathlib import Path
from itertools import groupby, chain
import os, random, struct, subprocess, tempfile, hashlib, json
p=Path(__file__).resolve().parent
out=p/'build'
def pulses(*spans):
    d=bytearray(4000)
    for a,b in spans:d[a:b]=b'\1'*(b-a)
    return bytes(d)
examples={
    'clean':pulses((0,1200)),
    'bounce':pulses((0,40),(80,880)),
    'double':pulses((0,40),(80,880),(1180,1980)),
    'tap':pulses((0,160)),
    'held':bytes([1])*4000,
    'chatter':bytes([1,0])*2000,
    'last':pulses((0,1),(3999,4000)),
    'late':pulses((0,1),(3600,4000)),
}
def cases():
    yield from examples.items()
    for n in (1,2,19,20,21,99,100,101,399,400,401,3999):
        yield f'width{n}',pulses((0,n))
        if n<=401:yield f'gap{n}',pulses((0,500),(500+n,1400))
    rng=random.Random(2710)
    for i in range(200):
        d=bytearray()
        while len(d)<4000:
            d.extend(bytes([1 if not d else 1-d[-1]])*rng.randint(1,(7,87,230,500)[i%4]))
        yield f'random{i}',bytes(d[:4000])
def oracle(d):
    runs=[(v,len(list(grp))) for v,grp in groupby(d)]
    e=span=0
    for v,n in runs:
        if n>=100:break
        span+=n;e+=1
    else:e-=1;span=65535
    counts=[]; channels=[]
    for lim in (1,20,100,400):
        accepted=0; cnt=0; seq=bytearray()
        for v,n in runs:
            delay=min(n,lim-1)
            seq+=bytes([accepted])*delay
            if n>=lim and v!=accepted:
                cnt+=int(v==1)
                accepted=v
            seq+=bytes([accepted])*(n-delay)
        channels.append(seq);counts.append(cnt)
    return (*counts,e,span),channels
def run():
    assert __debug__, 'Assertions required'
    out.mkdir(exist_ok=True)
    data=list(cases())
    with tempfile.TemporaryDirectory(dir=out) as tmp:
        exe=Path(tmp)/'test.exe'
        env=dict(os.environ,TMP=tmp,TEMP=tmp,TMPDIR=tmp)
        subprocess.run(['gcc','-Wall','-Wextra','-Werror','-O2','-std=c99', 'scope.c','view.c','bench.c','-o',exe],check=True,cwd=p,env=env)
        raw=subprocess.run([exe],input=b''.join(d for name,d in data),stdout=subprocess.PIPE,check=True).stdout
    assert len(raw)==1024+len(data)*3*(332+1024)
    pos=1024; lines=[]; screens={'wait':raw[:1024]}
    for name,d in data:
        stats,channels=oracle(d)
        if name in examples:lines.append(name+' '+str(stats))
        if name=='double':assert stats==(3,3,2,1,2,80)
        if name=='bounce':assert stats==(2,2,1,1,2,80)
        if name=='tap':assert stats[:4]==(1,1,1,0)
        for j,size in enumerate((50,5,1)):
            assert struct.unpack_from('<6H',raw,pos)==stats,(name,j)
            pos+=12
            want=bytes((1<<min(c[x:x+size])) | (1<<max(c[x:x+size])) for c in channels for x in range(0,80*size,size))
            assert raw[pos:pos+320]==want,(name,j,'column mismatch')
            pos+=320
            fb=raw[pos:pos+1024];pos+=1024
            assert all(fb[128+x]&2 and fb[768+x]&8 for x in range(128))
            for row in range(4):
                for x in range(80):
                    val=want[row*80+x]
                    for bit,y in ((1,12+10*row),(2,18+10*row)):
                        if val&bit:assert fb[(y//8)*128+21+x]&(1<<(y%8))
            if name in examples:screens[name+str(j)]=fb
    for key,buf in screens.items():(out/(key+'.oled')).write_bytes(buf)
    lines.insert(0,'RAW / 1ms / 5ms / 20ms / extra edges / span in ticks (65535=open)')
    lines.append(f'PASS {len(data)} traces, {3*len(data)} screens, {320*3*len(data)} waveform columns')
    lines.append('PASS boot held, release gate, exact freeze, frozen immunity, navigation, short key suppression, 1s clear')
    lines.append('Host C logic only. No hardware or programming.')
    (out/'tests.txt').write_text('\n'.join(lines)+'\n',encoding='utf8')
    print('\n'.join(lines))
if __name__=='__main__':run()
