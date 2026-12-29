# grading for the dashboard picture: beams from the light behind the cylinder, embers, a soft flare on the keyhole
import numpy as np,cv2,sys
def dash(raw,w,h,W,H,lx,ly,kx,ky,exp,out,seed=4,embers=1,den=5):
    a=np.fromfile(raw,np.float32).reshape(h,w,3)[...,::-1]*exp
    # kill lone hot pixels, then clean the noise in a compressed range
    m=cv2.medianBlur(a,3); l=a.max(2); lm=m.max(2); a=np.where((l>lm*1.6+.05)[...,None],m,a)
    if den:
        t=np.sqrt(a/(1+a)); i=(np.clip(t,0,1)*255).astype(np.uint8); d=cv2.fastNlMeansDenoisingColored(i,None,den,den,5,15).astype(np.float32)/255; lowf=cv2.GaussianBlur(t,(0,0),1.6*w/960); d=np.where((l<.25)[...,None],.45*d+.55*cv2.bilateralFilter(lowf.astype(np.float32),5,.06,3),d); d=np.clip(d,0,.985); a=(d*d)/(1-d*d)
    a=cv2.resize(a,(W,H),interpolation=cv2.INTER_CUBIC).clip(0); s=W/1920
    # beams
    q=cv2.resize(a,(W//4,H//4),interpolation=cv2.INTER_AREA); b=np.clip(q.mean(2)-.62,0,2.2); cx,cy=lx*W/4,ly*H/4; cur=np.zeros_like(b); tw=0
    for j in range(72):
        z=1+j*.0155; w_=np.exp(-j/21.); tw+=w_; T=np.float32([[z,0,cx-cx*z],[0,z,cy-cy*z]]); cur+=w_*cv2.warpAffine(b,T,(b.shape[1],b.shape[0]),flags=cv2.INTER_LINEAR)
    cur/=tw
    yy,xx=np.mgrid[0:H//4,0:W//4]; r=np.hypot(xx-cx,yy-cy)/(W/4); acc=cur*np.exp(-r*.9); acc=cv2.GaussianBlur(acc,(0,0),1.1*s)
    a+=cv2.resize(acc,(W,H),interpolation=cv2.INTER_CUBIC)[...,None]*np.array([1.0,.40,.62],np.float32)*1.05
    # glow
    lo=np.maximum(q-.7,0); g=cv2.GaussianBlur(lo,(0,0),7*s)*.30+cv2.GaussianBlur(lo,(0,0),28*s)*.22; a+=cv2.resize(g,(W,H),interpolation=cv2.INTER_CUBIC)
    # thin flare through the keyhole
    Y,X=np.mgrid[0:H,0:W].astype(np.float32); fl=np.exp(-np.abs(Y-ky*H)/(1.5*s))*np.exp(-np.abs(X-kx*W)/(150*s)); a+=fl[...,None]*np.array([1.0,.55,.8],np.float32)*.55
    if embers:
        R=np.random.default_rng(seed); e=np.zeros((H,W),np.float32)
        for i in range(150):
            x=R.normal(lx,.24)*W; y=R.uniform(.05,.97)*H; z=R.random()**5; rad=(.65+z*2.6)*s; br=(1.1 if z<.35 else .22)*R.uniform(.25,1); ang=R.normal(-1.1,.5); L=rad*R.uniform(0,1.1)
            p=int(rad*5+L+3); x0,y0=int(x),int(y)
            if x0-p<0 or y0-p<0 or x0+p>=W or y0+p>=H: continue
            gy,gx=np.mgrid[-p:p+1,-p:p+1].astype(np.float32); u=gx*np.cos(ang)+gy*np.sin(ang); v=-gx*np.sin(ang)+gy*np.cos(ang); u=np.maximum(np.abs(u)-L*.5,0); e[y0-p:y0+p+1,x0-p:x0+p+1]+=br*np.exp(-(u*u+v*v)/(rad*rad*.9))
        a+=e[...,None]*np.array([1.0,.62,.85],np.float32)
    a=(a*(2.51*a+.03))/(a*(2.43*a+.59)+.14); i=np.clip(a,0,1)**(1/2.2)
    i=np.clip((i-.035)/(1-.035),0,1); lum=i.mean(2,keepdims=True); i=np.clip(lum+(i-lum)*1.10,0,1); i*=(.84+.18*np.clip(lum*2.4,0,1))
    vg=1-.30*np.clip(np.hypot((X/W-.56)*1.15,(Y/H-.5)*1.0)-.38,0,1)[...,None]; i*=vg
    i=np.clip(i+np.random.default_rng(2).normal(0,.0052,(H,W,1)),0,1); o=(i*255+np.random.default_rng(3).random((H,W,3))).clip(0,255).astype(np.uint8)
    cv2.imwrite(out,o,[cv2.IMWRITE_JPEG_QUALITY,92] if out.endswith('jpg') else []); return o
if __name__=='__main__': a=sys.argv; dash(a[1],int(a[2]),int(a[3]),int(a[4]),int(a[5]),*map(float,a[6:11]),a[11])
