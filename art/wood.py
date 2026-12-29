# MADHOUSE pictures as a three-ink woodcut: every tone is a carved line, nothing is blurred or shaded. StoneByte 2026
import numpy as np, math
from PIL import Image, ImageDraw
from scipy.ndimage import gaussian_filter, map_coordinates
K=np.array((0,0,0.)); V=np.array((116,52,255.)); W=np.array((255,255,255.)); D=np.array((44,12,120.))
class Cut:
    def __init__(s,w,h,ss=2,seed=3):
        s.w,s.h,s.ss=w,h,ss; s.W,s.H=w*ss,h*ss; s.y,s.x=np.mgrid[0:s.H,0:s.W].astype(np.float32)/ss; s.c=np.zeros((s.H,s.W,3),np.float32); s.r=np.random.default_rng(seed); s.T=s.r.random((4096,64)).astype(np.float32)
        a=s.r.standard_normal((s.H//8+2,s.W//8+2)); s.n=s.up(gaussian_filter(a,5)); s.f=s.up(gaussian_filter(s.r.standard_normal((s.H//4+2,s.W//4+2)),1.1),4)
    def up(s,a,k=8): a=a/a.std(); return map_coordinates(a,[(s.y*s.ss)/k,(s.x*s.ss)/k],order=1,mode='nearest').astype(np.float32)
    def poly(s,p):
        i=Image.new('L',(s.W,s.H)); ImageDraw.Draw(i).polygon([(a*s.ss,b*s.ss) for a,b in p],fill=1); return np.asarray(i).astype(bool)
    def disc(s,x,y,r): return (s.x-x)**2+(s.y-y)**2<r*r
    def put(s,m,ink): s.c[m]=ink
    def carve(s,m,ink,u,v,per,t,wob=.10,run=70,cut=.0,key=0):
        """gouge lines across u, running along v; t (0..1) is how much of the block is cut away"""
        q=u/per+s.n*wob; i=np.floor(q); fr=np.abs(q-i-.5)*2; j=v/run; a=np.floor(j).astype(np.int64); b=(j-a).astype(np.float32); b=b*b*(3-2*b); ii=(i.astype(np.int64)*7+key*911)%4096
        n=s.T[ii,a%64]*(1-b)+s.T[ii,(a+1)%64]*b; w=t*(1+(n-.5)*.75)+s.f*.035; g=m&(fr<w)
        if cut: g&=n>cut
        s.c[g]=ink
    def save(s,p=None,q=92):
        i=Image.fromarray(s.c.clip(0,255).astype(np.uint8)).resize((s.w,s.h),Image.LANCZOS)
        if p: i.save(p,quality=q,subsampling=0,optimize=True)
        return i
MARK=[(10,100),(10,40),(30,14),(54,51),(74,2),(96,36),(96,100)]
def cylinder(s,x,y,r,turn=0,ink=W,sky=V,holes=K,lit=(-.7,-.7)):
    m=s.disc(x,y,r); rot=lambda a,d:(x+math.cos(a+turn)*d*r/100,y+math.sin(a+turn)*d*r/100)
    for k in range(6): m&=~s.disc(*rot(math.pi/6+k*math.pi/3,113),24*r/100)
    s.put(m,ink); dx,dy=s.x-x,s.y-y; R=np.hypot(dx,dy); A=np.arctan2(dy,dx); sh=(dx*lit[0]+dy*lit[1])/r
    s.carve(m&(R>r*.36),K,R,A*r,r*.052,np.clip(.42-sh*.62,0,.86),wob=.05,run=r*.5,cut=.18,key=2)
    for k in range(6):
        cx,cy=rot(k*math.pi/3,63); rr=np.hypot(s.x-cx,s.y-cy); s.put(rr<26.5*r/100,ink); s.put(rr<22*r/100,holes); h=(rr<19.5*r/100)&(rr>6*r/100); s.carve(h,sky,rr,np.arctan2(s.y-cy,s.x-cx)*20,r*.035,np.clip(.30+((s.x-cx)*-lit[0]+(s.y-cy)*-lit[1])/(r*.22)*.55,0,.8),wob=.04,run=9,key=k+5)
    s.put(R<r*.30,ink); s.carve(R<r*.29,K,R,A*r,r*.045,np.clip(.35-sh*1.2,0,.8),wob=.04,run=r*.3,key=33); s.put(R<r*.085,holes); return m
def house(s,x,base,sc,sx=1,lean=0,ink=K,line=V,edge=W,key=9,lights=True,planks=.16,moon=(0,0),per=None):
    f=lambda a,b:(x+(a-53)*sc*sx+(100-b)*sc*lean,base-(100-b)*sc); p=[f(a,b) for a,b in MARK]; m=s.poly(p); s.put(m,ink)
    u=(s.x-(base-s.y)*lean-x)/sx; per=per or sc*5.2; side=1 if moon[0]>x else -1; t=np.clip(planks+side*u/(sc*86)*.42,0,.75); s.carve(m,line,u,s.y,per,t,wob=.10,run=sc*26,cut=.26,key=key)
    # each roof edge that looks at the light is left standing as a bright line
    for (a,b),lift in ((((10,40),(30,14)),1),(((30,14),(54,51)),0),(((54,51),(74,2)),1),(((74,2),(96,36)),0)):
        A,B=f(*a),f(*b); L=math.hypot(B[0]-A[0],B[1]-A[1]); nx,ny=(B[1]-A[1])/L,-(B[0]-A[0])/L; mx,my=(A[0]+B[0])/2,(A[1]+B[1])/2; g=((moon[0]-mx)*nx+(moon[1]-my)*ny)/max(1,math.hypot(moon[0]-mx,moon[1]-my)); w=sc*(1.0+2.6*max(0,g)); s.put(s.poly([A,B,(B[0]-nx*w,B[1]-ny*w),(A[0]-nx*w,A[1]-ny*w)])&m,edge if g>.05 else line)
    if lights=='win':
        for a,b,w_,h_ in ((22,46,9,13),(70,44,9,15),(20,74,11,12),(44,70,9,14),(76,72,8,13)):
            if (a*7+key)%5: s.put(s.poly([f(a,b),f(a+w_,b-1.5),f(a+w_+.8,b+h_),f(a-.5,b+h_-1)]),edge); s.put(s.poly([f(a+w_*.44,b),f(a+w_*.56,b),f(a+w_*.58,b+h_),f(a+w_*.44,b+h_)]),ink)
    elif lights:
        k=f(52,61); s.put(s.disc(k[0],k[1],9*sc),edge); s.put(s.poly([f(48.6,60),f(55.4,60),f(60,86),f(44,86)]),edge)
    return f
def rays(s,x,y,m,per=.052,t0=.5,far=900,ink=K,key=1):
    dx,dy=s.x-x,s.y-y; R=np.hypot(dx,dy); A=np.arctan2(dx,-dy); s.carve(m,ink,A,R,per,np.clip(t0+(R/far)*.42,0,.97),wob=.16,run=far*.16,cut=0,key=key)
def ground(s,base,x,beam=True,ink=K,line=V,edge=W):
    m=s.y>=base; s.put(m,ink); d=((s.y-base)/(s.h-base+1)).clip(0); s.carve(m,line,np.log1p(d*9)*s.h*.11,s.x,s.h*.0125,np.clip(.30-d*.12,0,1),wob=.22,run=s.w*.045,cut=.44,key=77)
    if beam:
        h=s.h-base; b=s.poly([(x-h*.05,base),(x+h*.05,base),(x+h*.62,s.h+4),(x-h*.62,s.h+4)]); s.put(b,edge); s.carve(b,ink,np.log1p(d*9)*s.h*.11,s.x,s.h*.0125,np.clip(.10+d*.5,0,.8),wob=.2,run=s.w*.02,cut=.2,key=81)
def scene(w,h,moon,big,row,base,ss=2,beam=True,far=None,seed=3,hollow=False):
    s=Cut(w,h,ss,seed); s.put(s.x>-1,V); mx,my,mr,tn=moon; rays(s,mx,my,s.y<base+2,far=far or w*.62); halo=s.disc(mx,my,mr*1.16); s.put(halo,V); hollow or cylinder(s,mx,my,mr,tn); s.fg=s.y>=base+2; hm=lambda f:s.poly([f(a,b) for a,b in MARK])
    for i,(x,sc,sx,ln) in enumerate(row): s.fg=s.fg|hm(house(s,x,base+2,sc,sx,ln,ink=K,line=D if i%2 else V,edge=V,key=100+i*13,lights='win',planks=.05,moon=(mx,my)))
    f=house(s,big[0],base+3,big[1],big[2] if len(big)>2 else 1,0,moon=(mx,my)); s.fg=s.fg|hm(f); ground(s,base+2,f(52,86)[0],beam); return s
sys_path='../src'
def letters(s,x,y,h,ink=W,t='MADHOUSE',shadow=None):
    import sys; sys.path.insert(0,sys_path); import word; w,o=word.layout(t); k=h/1.24; i=Image.new('L',(s.W,s.H)); d=ImageDraw.Draw(i); r=word.SW*k*s.ss
    # square-cornered strokes, joined to a point like the logo
    from shapely.geometry import LineString; from shapely.ops import unary_union
    g=unary_union([LineString([((x+a*k)*s.ss,(y+(1.24-b)*k)*s.ss) for a,b in q]).buffer(r/2,cap_style=2,join_style=2,mitre_limit=8) for q in o])
    for p in (g.geoms if hasattr(g,'geoms') else [g]):
        d.polygon(list(p.exterior.coords),fill=1); [d.polygon(list(q.coords),fill=0) for q in p.interiors]
    m=np.asarray(i).astype(bool)
    if shadow is not None:
        n=int(h*.09*s.ss)
        z=np.zeros_like(m)
        for q in range(1,n+1): z[q:,q:]|=m[:-q,:-q]
        s.put(z,shadow)
    s.put(m,ink); return w*k
def pal(i,p,n=20): i.convert('RGB').quantize(n,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE).save(p,optimize=True); import os; print(p,os.path.getsize(p))
def cutout(s,m,p,box=None,n=24):
    """transparent picture of the part under m (a mask at full size)"""
    a=Image.fromarray((m*255).astype(np.uint8)).resize((s.w,s.h),Image.LANCZOS); i=s.save().convert('RGBA'); i.putalpha(a); i=i.crop(box) if box else i; q=i.quantize(n,method=Image.Quantize.FASTOCTREE); q.save(p,optimize=True); import os; print(p,i.size,os.path.getsize(p))
if __name__=='__main__':
    import sys; O='out/'; import os; os.makedirs(O,exist_ok=True); what=sys.argv[1:] or ['home','banner','cover','cut','icon']
    if 'home' in what: s=scene(1920,900,(1395,350,270,.18),(1120,5.9),[(790,2.4,1.1,.05),(930,3.2,.86,-.05),(1500,3.6,1.0,.04),(1680,2.8,1.15,-.06),(1840,3.5,.9,.05),(640,1.8,1,-.04)],735,far=610); pal(s.save(),O+'home.png')
    if 'banner' in what:
        s=Cut(1920,620,2,8); s.put(s.x>-1,V); rays(s,1470,300,s.x>-1,per=.045,far=820); s.put(s.disc(1470,300,250),V); cylinder(s,1470,300,222,.35); house(s,1470,640,3.9,1,0,moon=(1700,120)); pal(s.save(),O+'banner.png')
    if 'cover' in what:
        s=Cut(520,660,2,5); s.put(s.x>-1,V); rays(s,300,235,s.y<560,per=.075,far=520); s.put(s.disc(300,235,165),V); cylinder(s,300,235,146,.2); house(s,120,562,2.0,1,.05,edge=V,lights='win',key=31,moon=(300,200)); house(s,430,562,2.3,.9,-.05,edge=V,lights='win',key=57,moon=(300,200)); f=house(s,262,563,3.4,1,0,moon=(420,200)); ground(s,562,f(52,86)[0]); pal(s.save(),O+'cover.png')
    if 'cut' in what:
        s=Cut(900,900,2,4); m=s.disc(450,450,440); s.put(s.x>-1,V); c=cylinder(s,450,450,430,0); cutout(s,c,O+'cyl.png'); s=Cut(900,880,2,9); s.put(s.x>-1,W); before=s.c.copy(); f=house(s,450,872,8.9,1,0,moon=(800,100)); m=s.poly([f(a,b) for a,b in MARK]); cutout(s,m,O+'cut.png')
    if 'icon' in what:
        sys.path.insert(0,sys_path)
        s=Cut(1024,1024,2,12); s.put(s.x>-1,V); rays(s,600,350,s.y<800,per=.075,far=760); s.put(s.disc(600,350,278),V); cylinder(s,600,350,246,.15); f=house(s,500,770,6.6,1,0,moon=(820,200),planks=.12); m=s.y>=760; s.put(m,K); import word; k=(1024-104)/word.layout()[0]; letters(s,52,808,k*1.24); s.save().resize((512,512),Image.LANCZOS).save(O+'icon0.png',optimize=True); print(os.path.getsize(O+'icon0.png'))
    if 'dash' in what:
        s=scene(3840,2160,(2830,860,610,.18),(2230,13.6),[(1500,5.6,1.1,.05),(1800,7.4,.86,-.05),(3080,8.3,1.0,.04),(3420,6.4,1.15,-.06),(3720,7.8,.9,.05),(1180,4.2,1,-.04)],1800,ss=1,far=1500); s.save().save(O+'pic0.png'); 
        s=Cut(3840,2160,1,21); s.put(s.x>-1,V); rays(s,1920,980,s.x>-1,per=.04,far=2100); s.put(s.disc(1920,980,1010),V); cylinder(s,1920,980,900,.3); house(s,1920,2200,15.5,1,0,moon=(2900,400)); s.save().save(O+'pic1.png')

    if 'layers' in what:      # the same prints in two sheets, so the page can turn the cylinder between them
        row=[(790,2.4,1.1,.05),(930,3.2,.86,-.05),(1500,3.6,1.0,.04),(1680,2.8,1.15,-.06),(1840,3.5,.9,.05),(640,1.8,1,-.04)]
        s=scene(1920,900,(1395,350,270,.18),(1120,5.9),row,735,far=610,hollow=True); cutout(s,s.fg,O+'home_f.png',(560,0,1920,900),16); s=Cut(1920,900,2,3); s.put(s.x>-1,V); rays(s,1395,350,s.y<737,far=610); s.put(s.y>=737,K); s.put(s.disc(1395,350,313),V)
        t=scene(1920,900,(1395,350,270,.18),(1120,5.9),row,735,far=610,hollow=True); g=s.y>=737; s.c[g]=t.c[g]; pal(s.save(),O+'home_b.png',12)
        row=[(105,2.0,1,.05),(440,2.3,.9,-.05)]; s=scene(520,660,(300,225,146,.2),(262,3.4),row,562,far=520,hollow=True,seed=5); cutout(s,s.fg,O+'cover_f.png',(0,150,520,660),16)
        s=Cut(520,660,2,5); s.put(s.x>-1,V); rays(s,300,225,s.x>-1,per=.075,far=520); s.put(s.disc(300,225,169),V); pal(s.save(),O+'cover_b.png',12)
