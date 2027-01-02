# The letters of the in-game menu, drawn from MADHOUSE's own fonts into plain coverage maps
import sys
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont as inst
from PIL import Image,ImageDraw,ImageFont
o='/* made by menufont.py */\n#include <stdint.h>\ntypedef struct{int h,base;const uint32_t*at;const uint8_t*w;const uint8_t*px;}mfont;\n'
for nm,src,wg,sz in (('body','font.woff2',560,21),('head','head.woff2',800,40)):
    t=TTFont(src); t.flavor=None
    if 'fvar' in t: t=inst(t,{a.axisTag:min(max(wg,a.minValue),a.maxValue) if a.axisTag=='wght' else a.defaultValue for a in t['fvar'].axes})
    p='/tmp/mf_%s.ttf'%nm; t.save(p); f=ImageFont.truetype(p,sz); a,d=f.getmetrics(); h=a+d; at=[];ws=[];px=bytearray()
    for c in range(32,127):
        w=max(1,round(f.getlength(chr(c)))); im=Image.new('L',(w+2,h),0); ImageDraw.Draw(im).text((0,0),chr(c),255,f); im=im.crop((0,0,w,h)); at.append(len(px)); ws.append(w); px+=im.tobytes()
    assert max(ws)<256
    o+='static const uint32_t %s_at[]={%s};static const uint8_t %s_w[]={%s};static const uint8_t %s_px[]={%s};static const mfont %s={%d,%d,%s_at,%s_w,%s_px};\n'%(nm,','.join(map(str,at)),nm,','.join(map(str,ws)),nm,','.join(map(str,px)),nm,h,a,nm,nm,nm)
open('ue/menu_font.h','w').write(o)
