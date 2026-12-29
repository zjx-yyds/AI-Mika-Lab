"""Build in disposable copies. This script never opens a device or programs a board."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent
EXPECTED = json.loads((ROOT / 'docs/firmware.json').read_text('utf-8'))
PLANS = {
    '01-station': ('prepare.py', 'test.py', 'station/make.py'),
    '02-relevel': (None, 'test.py', 'build_local.py'),
    '03-lightgate': (None, 'test.py', 'build_local.py'),
    '04-beat': (None, 'offline.py', 'build_local.py'),
    '05-keyscope': (None, 'test.py', 'build.py'),
    '06-starbreak': ('logo.py', 'test.py', 'build_local.py'),
    '07-road': ('logo.py', 'test.py', 'build_local.py'),
    '08-chrono': ('glyphs.py', 'test.py', 'build_local.py'),
}
DESKTOP = {
    '07-road': 'Rush64.exe',
    '08-chrono': 'Chrono08.exe',
}


def check(name, build, dest):
    prepare, test, compile_script = PLANS[name]
    need = ['MIKA_CC', 'MIKA_DFP', 'MIKA_VENDOR'] if build else []
    if name == '01-station' and not build:
        need = ['MIKA_VENDOR']
    for key in need:
        if not os.getenv(key) or not Path(os.environ[key]).is_absolute() or not Path(os.environ[key]).exists():
            raise ValueError('Please set ' + key + ' to an existing absolute path.')
    with tempfile.TemporaryDirectory(prefix='mika-', dir=dest) as tmp:
        folder = Path(tmp) / name
        shutil.copytree(ROOT / 'projects' / name, folder,
                        ignore=shutil.ignore_patterns('build', '*.exe', '__pycache__', 'photos', 'artwork'))
        if name == '08-chrono':
            subprocess.run([sys.executable, '-B', 'design.py'], cwd=folder, check=True)
            for generated in ('maps.h', 'solutions.json'):
                original = ROOT / 'projects' / name / generated
                if original.read_text('utf-8').rstrip() != (folder / generated).read_text('utf-8').rstrip():
                    raise ValueError(f'{generated} does not match rooms.json. Re-run design.py in the project.')
        steps = [prepare, test]
        if name in DESKTOP:
            steps.append('desktop.py')
        if name == '08-chrono':
            steps.append('wincheck.py')
        if build:
            steps.append(compile_script)
        for step in steps:
            if step:
                subprocess.run([sys.executable, '-B', step], cwd=folder, check=True)
        files = folder / 'build'
        if build:
            results = list(files.rglob('*.hex'))
            if len(results) != 1:
                raise RuntimeError('Expected one HEX file')
            hexf = results[0]
            digest = hashlib.sha256(hexf.read_bytes()).hexdigest()
            ref = EXPECTED[name]
            if digest != ref:
                raise ValueError(f'HEX mismatch. Expected {ref}, got {digest}. Check tools, fonts and WXM_Demo.')
            print('HEX MATCH', name, digest)
            shutil.copy2(hexf, dest / hexf.name)
        if name in DESKTOP:
            shutil.copy2(folder / DESKTOP[name], dest / DESKTOP[name])
        if name == '04-beat':
            shutil.copy2(folder / 'preview.html', dest / 'preview.html')
        if name == '01-station':
            shutil.copy2(folder / 'station/desktop/MikaStation.exe', dest / 'MikaStation.exe')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('project', choices=['all'] + list(PLANS))
    parser.add_argument('--build', action='store_true', help='Also compile with XC8 and compare HEX digests')
    args = parser.parse_args()
    failed = []
    for name in (PLANS if args.project == 'all' else [args.project]):
        print('Checking', name, flush=True)
        dest = ROOT / 'out' / name
        dest.mkdir(exist_ok=True, parents=True)
        try:
            check(name, args.build, dest)
        except (OSError, ValueError, RuntimeError, subprocess.CalledProcessError, StopIteration) as exc:
            print('FAILED', name, repr(exc))
            failed.append(name)
        else:
            print('PASS', name, flush=True)
    if failed:
        sys.exit('Failed projects: ' + ', '.join(failed))


if __name__ == '__main__':
    main()
