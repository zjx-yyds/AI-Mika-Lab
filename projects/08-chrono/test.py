from pathlib import Path
import os,subprocess,json,hashlib
import design
s=Path(__file__).resolve().parent
b=s/'build';b.mkdir(exist_ok=True)
env=dict(os.environ,TEMP=str(b),TMP=str(b),TMPDIR=str(b))
def cases():
    rooms=json.loads((s/'rooms.json').read_text('ascii'))
    refs=json.loads((s/'solutions.json').read_text('ascii'))
    assert len(rooms)==len(refs)==24
    def pack(xs):return list(xs)+[255]*(3-len(xs))
    with (b/'cases.bin').open('wb') as f:
        for i,room in enumerate(rooms):
            probes,guide,node,goals=design.solve(room,5000,probe=True)
            assert len(guide)>=refs[i]['entries']
            for state,p,k,nb,x in probes:
                if state not in guide:continue
                row=[i,p,*pack(state[0]),guide[state][1],k]
                if nb:
                    v=node(nb,x)
                    row+=[x,*pack(nb),int(v not in guide),guide.get(v,(0,0))[1]]
                else:row+=[255]*6
                f.write(bytes(row))
def run(opt):
    exe=b/('verify'+opt[-1]+'.exe')
    subprocess.run(['gcc',opt,'-std=c99','-Wall','-Wextra','-Werror','-static','bench.c','view.c','save.c','-o',exe],cwd=s,env=env,check=True)
    p=subprocess.run([exe],cwd=s,env=env,capture_output=True,timeout=60)
    if p.returncode:raise RuntimeError(p.stdout+p.stderr)
    subprocess.run([exe,'record'],input=bytes([2])+bytes(6200),cwd=s,env=env,check=True)
    return p.stdout.decode().replace('\r',''),hashlib.sha256((b/'movie.bin').read_bytes()).hexdigest()
if __name__=='__main__':
    cases()
    a=run('-O0');c=run('-O2');assert a==c
    log=c[0]+'PASS identical 6201-frame OLED and state replay -O0/-O2 '+c[1]+'\n'
    print(log);(b/'tests.txt').write_text(log,encoding='utf8')
