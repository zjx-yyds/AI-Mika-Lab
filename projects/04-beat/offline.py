"""Run the real state machine and OLED renderer on a PC, without device I/O."""
from pathlib import Path
import base64, subprocess, tempfile, os

here = Path(__file__).resolve().parent
build = here/'build'
build.mkdir(exist_ok=True)
with tempfile.TemporaryDirectory(dir=build) as path:
    wd = Path(path)
    env = dict(os.environ, TEMP=path, TMP=path, TMPDIR=path)
    exe = wd/'check.exe'
    sources = [here/name for name in ('offline_test.c', 'beat.c', 'view.c')]
    subprocess.run(['gcc','-std=c99','-O2','-Wall','-Wextra','-Werror',*sources,'-o',exe],
                   cwd=wd,env=env,check=True)
    run = subprocess.run([exe],cwd=wd,capture_output=True,check=True)
    frames = (wd/'frames.bin').read_bytes()
    assert len(frames)==15*1024
    # Page three alone must change by exactly the 24 bytes written over I2C.
    for n in range(4):
        frame = frames[(n+2)*1024:(n+3)*1024]
        start = 384+4+32*n
        assert frame[start:start+24]==bytes([255])*24
        assert frame[:start]==frames[1024:1024+start]
        assert frame[start+24:]==frames[1024+start+24:2048]
    status=run.stderr.decode('ascii').strip()+'\nPASS 15 OLED frames, 4 partial updates\n'
    print(status)
    (build/'tests.txt').write_text(status,encoding='ascii')
    template=(here/'preview.template').read_text(encoding='utf8')
    (here/'preview.html').write_text(template.replace('@FRAMES@',base64.b64encode(frames).decode('ascii')),encoding='utf8')
