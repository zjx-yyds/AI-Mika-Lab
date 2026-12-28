"""Local build. No device communication or programming."""
from pathlib import Path
import sys, os, subprocess, tempfile, hashlib, re, json
s=Path(__file__).resolve().parent
root=s.parent
sys.dont_write_bytecode=True
CC=Path(os.getenv('MIKA_CC',root/'tools/xc8-v4.00/bin/xc8-cc.exe'))
DFP=Path(os.getenv('MIKA_DFP',root/'tools/PIC18F-Q_DFP/1.31.492/xc8'))
vendor=Path(os.getenv('MIKA_VENDOR',root/'official/WXM_Demo-source'))
def check_hex(path):
    base=0
    mem={}
    done=False
    for line in path.read_text('ascii').splitlines():
        rec=bytes.fromhex(line[1:])
        if done or not line.startswith(':') or len(rec)!=rec[0]+5 or sum(rec)%256:
            raise ValueError('HEX record')
        typ=rec[3]
        if typ==4:base=int.from_bytes(rec[4:6],'big')<<16
        elif typ==1:done=True
        elif typ==0:
            addr=base+int.from_bytes(rec[1:3],'big')
            for i,b in enumerate(rec[4:-1]):
                if mem.setdefault(addr+i,b)!=b:raise ValueError('Overlap')
        else:raise ValueError('Unknown record type')
    if not done or 0 not in mem or not mem[0x300007]&32 or mem[0x300004]&96 or mem[0x300000]&112:
        raise ValueError('Reset/LVP/watchdog/oscillator')
    return mem
src=[s/(x+'.c') for x in ('main','scope','view')]+[vendor/(x+'.c') for x in ('i2c_hw',)]
out=s/'build'
out.mkdir(exist_ok=True)
with tempfile.TemporaryDirectory(dir=out) as tmp:
    env=dict(os.environ,TMP=tmp,TEMP=tmp,TMPDIR=tmp)
    def run(cmd):
        p=subprocess.run(cmd,cwd=tmp,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
        log=p.stdout.decode('utf8','replace')
        if p.returncode:sys.exit(log[-2200:])
        return log
    log=run([CC,'-mcpu=18F27Q10','-mdfp='+DFP.as_posix(),'-O1','-std=c99','-I'+vendor.as_posix(),'-Wl,-Map=bounce.map','-o','bounce.elf',*src])
    print(log[-1600:])
    (out/'compile.log').write_text(log,encoding='utf8')
    hx=Path(tmp)/'bounce.hex'
    mem=check_hex(hx)
    asm=run([CC.with_name('pic-objdump.exe'),'-d','bounce.elf'])
    (out/'firmware.asm').write_text(asm,encoding='utf8')
    addr=int(re.search(r'^([\da-fA-F]+) <_main>:',asm,re.M)[1],16)
    if bytes(mem[addr+i] for i in range(4))!=bytes.fromhex('82 96 87 96'):sys.exit('RA3 guard failed')
    from audit import check
    estimate=check(asm,mem)
    digest=hashlib.sha256(hx.read_bytes()).hexdigest()
    (out/'bounce.hex').write_bytes(hx.read_bytes())
    (out/'verified.json').write_text(json.dumps(dict(sha256=digest,device='PIC18F27Q10',ra3_guard=True,hex_checked=True,cycles_estimate=estimate,tick_budget=800),indent=2))
    print("PASS: RA3, reset, LVP, clock, watchdog, HEX checksum",digest)
