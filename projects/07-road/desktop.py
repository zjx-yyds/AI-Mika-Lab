from pathlib import Path
import subprocess,os
s=Path(__file__).resolve().parent
b=s/'build';b.mkdir(exist_ok=True)
env=dict(os.environ,TEMP=str(b),TMP=str(b),TMPDIR=str(b))
subprocess.run(['gcc','-std=c99','-O2','-Wall','-Wextra','-Werror','-static','-finput-charset=UTF-8','-mwindows','race.c','view.c','save.c','desktop.c','-lgdi32','-o','Rush64.exe'],cwd=s,env=env,check=True)
subprocess.run([s/'Rush64.exe','--selftest'],cwd=s,env=env,check=True,timeout=15,creationflags=subprocess.CREATE_NO_WINDOW)
print('PASS: Win32 offscreen GDI pixel readback, keys, calibration, play and pause')
