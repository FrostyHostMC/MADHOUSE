# App icon: the rendered house with the lettering under it.
import cairocffi as c, word, io, sys
from PIL import Image
im=Image.open(sys.argv[1]).convert('RGB').resize((1024,1024),Image.LANCZOS)
import numpy as np
a=np.asarray(im).astype(float); y=np.clip((np.arange(1024)-690)/170,0,1); t=(y*y*(3-2*y))[:,None,None]; lum=a.mean(2,keepdims=True); a=a*(1-t)+lum*np.array([.75,.35,1.25])*t; a*=(1-.9*(y*y*(3-2*y)))[:,None,None]; im=Image.fromarray(a.astype('uint8')).convert('RGBA'); b=io.BytesIO(); im.save(b,'PNG'); b.seek(0)
s=c.ImageSurface.create_from_png(b); x=c.Context(s)
w,o=word.layout(); k=800/w; x.translate(112,922); x.scale(k,-k); x.set_line_width(word.SW*1.08); x.set_miter_limit(8); x.set_source_rgb(1,1,1)
for st in o:
    x.move_to(*st[0]); [x.line_to(*p) for p in st[1:]]
x.stroke(); s.write_to_png('/tmp/ic.png'); Image.open('/tmp/ic.png').convert('RGB').resize((512,512),Image.LANCZOS).save('icon0.png',optimize=False)
