from PIL import ImageFont, Image, ImageDraw
from pathlib import Path
font=ImageFont.truetype('C:/Windows/Fonts/simsun.ttc',16)
rows=[]
for c in '\u661f\u9645\u7a81\u56f4':
    im=Image.new('L',(16,16))
    x,y,w,h=font.getbbox(c)
    ImageDraw.Draw(im).text((-x,-y),c,font=font,fill=255)
    rows.append([sum((im.getpixel((x,y))>=111)<<(15-x) for x in range(16)) for y in range(16)])
Path('title.h').write_text('static const uint16_t title[4][16]={\n'+',\n'.join('{'+','.join(hex(n) for n in row)+'}' for row in rows)+'};\n')
