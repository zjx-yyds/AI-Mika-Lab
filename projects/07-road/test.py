"""Offline checks only. Runs the C firmware logic using a mock EEPROM."""
from pathlib import Path
import subprocess,os,hashlib
s=Path(__file__).resolve().parent
b=s/'build';b.mkdir(exist_ok=True)
env=dict(os.environ,TEMP=str(b),TMP=str(b),TMPDIR=str(b))
def run(opt):
    exe=b/('bench'+opt[-1]+'.exe')
    subprocess.run(['gcc',opt,'-std=c99','-pedantic','-Wall','-Wextra','-Werror','-static','race.c','view.c','save.c','bench.c','-o',exe],cwd=s,env=env,check=True)
    p=subprocess.run([exe],cwd=s,env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=45)
    if p.returncode:
        print(p.stdout.decode(errors='replace'));raise SystemExit(p.returncode)
    return p.stdout,hashlib.sha256((b/'demo.raw').read_bytes()).hexdigest(),(b/'demo.csv').read_bytes()
if __name__=='__main__':
    a=run('-O0');c=run('-O2')
    if a!=c:raise RuntimeError('Playback / test result mismatch')
    log=c[0].decode().replace('\r','')+'PASS identical O0/O2 demo OLED stream '+c[1]+'\n'
    print(log);(b/'tests.txt').write_text(log,encoding='utf8')
