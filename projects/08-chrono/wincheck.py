"""Launch only a private copy, with an isolated save and no device access."""
from pathlib import Path
import subprocess, tempfile, shutil,time, ctypes as c
from ctypes import wintypes as w
import os
base=Path(__file__).resolve().parent
user=c.windll.user32
user.FindWindowW.argtypes=[w.LPCWSTR,w.LPCWSTR]
user.GetWindowThreadProcessId.argtypes=[w.HWND,c.POINTER(w.DWORD)]
user.PostMessageW.argtypes=[w.HWND,w.UINT,w.WPARAM,w.LPARAM]
def game(root,keylist):
    si=subprocess.STARTUPINFO()
    si.dwFlags|=subprocess.STARTF_USESHOWWINDOW
    si.wShowWindow=0
    p=subprocess.Popen([str(root/'Chrono08.exe')],cwd=root,startupinfo=si)
    hits=[]
    @c.WINFUNCTYPE(w.BOOL,w.HWND,w.LPARAM)
    def find(h,_):
        pid=w.DWORD()
        user.GetWindowThreadProcessId(h,c.byref(pid))
        if pid.value==p.pid:
            name=c.create_unicode_buffer(80)
            user.GetClassNameW(h,name,len(name))
            if name.value=="AI_Mika_Chrono08":hits.append(h)
        return True
    try:
        for _ in range(40):
            user.EnumWindows(find,0)
            if hits:break
            time.sleep(.05)
        assert hits and p.poll() is None
        h=hits[0];time.sleep(.25)
        for k in keylist:
            user.PostMessageW(h,0x100,k,0)
            time.sleep(.09)
            user.PostMessageW(h,0x101,k,0)
            time.sleep(.24)
        time.sleep(.4)
        user.PostMessageW(h,0x10,0,0)
        assert p.wait(timeout=4)==0
    finally:
        if p.poll() is None:p.terminate();p.wait()
with tempfile.TemporaryDirectory(dir=base/'build') as td:
    root=Path(td)
    shutil.copyfile(base/'Chrono08.exe',root/'Chrono08.exe')
    s=root/'Chrono08.sav'
    game(root,[13,39,39,39])
    original=s.read_bytes()
    assert len(original)==256 and original[8:12]==b'CH08' and original[13]==3 and original[37]&3==3
    import json
    path=json.loads((base/'solutions.json').read_text())[1]['path']
    game(root,[13]+[dict(U=38,D=40,L=37,R=39)[x] for x in path])
    new=s.read_bytes()
    assert new[8:48]==original[8:48] and new[72:76]==b'CH08' and new[78]==len(path) and new[101]&15==15
    original=new
    game(root,[27])
    assert s.read_bytes()==original
    s.write_bytes(b'foreign data')
    game(root,[13,39,39,39])
    assert s.read_bytes()==b'foreign data'
    print("PASS foreign file preserved")
    print("PASS private Win32 window: keyboard -> room 01 clear -> 3 stars -> reload -> room 02 clear -> autoplay no changes")
