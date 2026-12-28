from pathlib import Path
import os,sys,subprocess,hashlib,json,re,tempfile
s=Path(__file__).resolve().parent
root=s.parent
sys.path.insert(0,str(root))
from build import check_hex,CC,DFP
vendor=Path(os.environ['MIKA_VENDOR'])
out=root/'build/station'
out.mkdir(parents=True,exist_ok=True)
src=[s/(n+'.c') for n in ('main','station','display','logbook')]+[vendor/(n+'.c') for n in ('i2c_hw','keys_self','sht40','rpr0521rs','uart_self')]
with tempfile.TemporaryDirectory(dir=out) as tmp:
    env={**os.environ,'TMP':tmp,'TEMP':tmp}
    def run(args,name):
        p=subprocess.run(args,cwd=out,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
        (out/name).write_bytes(p.stdout)
        a=p.stdout.decode('utf8','replace')
        if p.returncode:print(a[-3600:]);sys.exit(p.returncode)
        return a
    print(run([CC,'-mcpu=18F27Q10','-mdfp='+DFP.as_posix(),'-O1','-std=c99','-I'+vendor.as_posix(),'-I'+(root/'clock').as_posix(),'-Wl,-Map=station.map','-o','station.elf',*src],'compile.log')[-1700:])
    hx=out/'station.hex';mem=check_hex(hx)
    listing=run([CC.with_name('pic-objdump.exe'),'-d','station.elf'],'asm.txt')
    addr=int(re.search(r'^([\da-fA-F]+) <_main>:',listing,re.M)[1],16)
    if bytes(mem[addr+i] for i in range(4))!=bytes.fromhex('82 96 87 96'):raise RuntimeError('RA3 guard')
    digest=hashlib.sha256(hx.read_bytes()).hexdigest()
    (out/'verified.json').write_text(json.dumps(dict(sha256=digest,device='PIC18F27Q10',ra3_guard=True),indent=2))
    print('HEX verified',digest)
