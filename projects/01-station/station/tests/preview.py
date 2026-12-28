from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import os
d=Path(__file__).resolve().parents[1]/'artwork'
panels=['home','trend','optics','events','clock','prefs']
captions=['01   实时温湿度','02   近 60 分钟','03   接近与环境光','04   最近一次超限','05   桌面时钟','06   阈值与唤醒']
f=ImageFont.truetype(os.environ['WINDIR']+'/Fonts/msyh.ttc',19)
out=Image.new('RGB',(1140,1010),'#eef3f4');draw=ImageDraw.Draw(out)
for p in d.glob('*.bin'):
    b=p.read_bytes()
    im=Image.new('RGB',(128,64),'#061720')
    for y in range(64):
        for x in range(128):
            if b[(y//8)*128+x] & (1<<(y%8)): im.putpixel((x,y),(121,235,255))
    im=im.resize((512,256),Image.Resampling.NEAREST)
    im.save(p.with_suffix('.png'))
    if p.stem in panels:
        i=panels.index(p.stem);x=38+(i%2)*552;y=65+(i//2)*318
        draw.text((x,y-35),captions[i],font=f,fill='#133c46')
        out.paste(im,(x,y))
draw.text((38,972),'微候    /    OLED 固件像素预览    ·    128 × 64    ·    模拟输入，非实拍',font=f,fill='#47636b')
out.save(d/'OLED.png')
