import os, subprocess,sys
from pathlib import Path
s=Path(__file__).resolve().parent/'station'
def run(*args,where=s):
 subprocess.run(args,cwd=where,check=True)
(s/'artwork').mkdir(exist_ok=True)
opts=['gcc','-std=c99','-O2','-Wall','-Wextra','-Werror','-DLOGBOOK_HOST']
run(*opts,'logbook.c','tests/logtest.c','-o','tests/logtest.exe')
run(s/'tests/logtest.exe')
run(*opts,'-Wno-unknown-pragmas','-I../clock/tests','-I'+os.environ['MIKA_VENDOR'],'-I../clock','tests/bench.c','station.c','display.c','logbook.c','-o','tests/bench.exe')
run(s/'tests/bench.exe')
run(sys.executable,'-B','tests/preview.py')
desktop=s/'desktop'
compiler=next(f for f in (Path(os.environ['WINDIR'])/'Microsoft.NET').glob('Framework*/v4.0.30319/csc.exe') if f.is_file())
run(compiler,'/nologo','/optimize+','/warnaserror+','/target:winexe','/out:MikaStation.exe','/reference:System.Drawing.dll','/reference:System.Windows.Forms.dll','Protocol.cs','Station.cs','Dashboard.cs','Tests.cs',where=desktop)
run(desktop/'MikaStation.exe','--test',where=desktop)
print((desktop/'test.log').read_text('utf-8-sig'))
