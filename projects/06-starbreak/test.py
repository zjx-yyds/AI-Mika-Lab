from pathlib import Path
import os,subprocess,hashlib
s=Path(__file__).resolve().parent
b=s/'build';b.mkdir(exist_ok=True)
env=dict(os.environ,TEMP=str(b),TMP=str(b),TMPDIR=str(b))
def run(opt):
    subprocess.run(['gcc','-std=c99',opt,'-Wall','-Wextra','-Werror','-pedantic','-static','flight.c','view.c','save.c','bench.c','-o','build/bench.exe'],cwd=s,env=env,check=True)
    p=subprocess.run([b/'bench.exe'],cwd=s,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=30)
    if p.returncode:
        print(p.stdout.decode(errors='replace'));raise SystemExit(p.returncode)
    return p.stdout,hashlib.sha256((b/'screen.raw').read_bytes()).hexdigest()
a=run('-O0')
z=run('-O2')
if a!=z:raise SystemExit('Replay mismatch')
log=a[0].decode().replace('\r','')+'PASS 8  identical O0/O2 frame stream SHA256 '+a[1]+'\n'
print(log)
(b/'tests.txt').write_text(log,encoding='utf8')
