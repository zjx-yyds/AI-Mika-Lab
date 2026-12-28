from pathlib import Path
import subprocess, os
s=Path(__file__).resolve().parent
out=s/'build'
out.mkdir(exist_ok=True)
env=dict(os.environ,TMP=str(out),TEMP=str(out),TMPDIR=str(out))
subprocess.run(['gcc','-std=c99','-O2','-Wall','-Wextra','-Werror','-pedantic','-static','gate.c','view.c','bench.c','-o','build/bench.exe','-lm'],cwd=s,env=env,check=True)
r=subprocess.check_output([out/'bench.exe'],cwd=s,env=env)
r+=subprocess.check_output([out/'bench.exe','trace'],cwd=s,input=(s/'trace.txt').read_bytes())
print(r.decode())
(out/'tests.txt').write_bytes(r)
