from pathlib import Path
import os,subprocess,sys,re
s=Path(__file__).resolve().parent
v=Path(os.environ['MIKA_VENDOR'])
data=(v/'oled.c').read_bytes().decode('latin1').split('asc2_0806',1)[1].split('};',1)[0]
rows=re.findall(r'\{\s*((?:0[xX][0-9a-fA-F]+\s*,\s*){5}0[xX][0-9a-fA-F]+)\s*\}',data)[:91]
if len(rows)!=91:sys.exit('Please use the WXM_Demo oled.c with asc2_0806 ASCII font.')
rows+=['0,8,54,65,65,0','0,0,0,127,0,0','0,65,65,54,8,0','0,8,4,8,16,8']
(s/'labs').mkdir(exist_ok=True)
(s/'labs/font.h').write_text('static const uint8_t font6[95][6]={\n'+',\n'.join('{'+x+'}' for x in rows)+'\n};\n',encoding='ascii')
subprocess.run([sys.executable,'-B','glyphs.py'],cwd=s/'station',check=True)
