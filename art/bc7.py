# 3840x2160 BC7 (mode 6) with a DX10 DDS header, as the PS5 home screen wants it
import numpy as np,struct,lzma,sys
from PIL import Image
W4=np.array([0,4,9,13,17,21,26,30,34,38,43,47,51,55,60,64],np.float32)/64
def enc(img):
    H,W=img.shape[:2]; b=img.reshape(H//4,4,W//4,4,3).transpose(0,2,1,3,4).reshape(-1,16,3).astype(np.float32); out=np.zeros((len(b),2),np.uint64)
    for s in range(0,len(b),65536):
        q=b[s:s+65536]; n=len(q); m=q.mean(1,keepdims=True); d=q-m; C=np.einsum('nij,nik->njk',d,d); v=np.ones((n,3),np.float32)
        for _ in range(8): v=np.einsum('njk,nk->nj',C,v); v/=np.linalg.norm(v,axis=1,keepdims=True)+1e-9
        t=np.einsum('nij,nj->ni',d,v); lo=m[:,0]+v*t.min(1,keepdims=True); hi=m[:,0]+v*t.max(1,keepdims=True); best=np.full(n,1e18); keep=None
        def quant(e,p): return np.clip(np.round((e-p)/2),0,127)
        for it in range(3):
            for pa in(0,1):
                for pb in(0,1):
                    a=quant(lo,pa); c=quant(hi,pb); A=a*2+pa; B=c*2+pb; pal=np.floor((A[:,None]*(64-W4[None,:,None]*64)+B[:,None]*W4[None,:,None]*64+32)/64); e=((q[:,:,None]-pal[:,None])**2).sum(3); ix=e.argmin(2); er=np.take_along_axis(e,ix[...,None],2).sum((1,2)); g=er<best
                    if keep is None: keep=[a.copy(),c.copy(),np.full(n,pa),np.full(n,pb),ix.copy()]
                    for k,x in zip(keep,(a,c,np.full(n,pa),np.full(n,pb),ix)): k[g]=x[g]
                    best=np.where(g,er,best)
            w=W4[keep[4]]; aa=((1-w)**2).sum(1); bb=(w**2).sum(1); ab=((1-w)*w).sum(1); D=aa*bb-ab*ab; okk=D>1e-4; X=np.einsum('ni,nij->nj',1-w,q); Y=np.einsum('ni,nij->nj',w,q); D=np.where(okk,D,1)[:,None]
            lo=np.where(okk[:,None],(X*bb[:,None]-Y*ab[:,None])/D,lo).clip(0,255); hi=np.where(okk[:,None],(Y*aa[:,None]-X*ab[:,None])/D,hi).clip(0,255)
        a,c,pa,pb,ix=keep; sw=ix[:,0]>7; a2=np.where(sw[:,None],c,a).astype(np.uint64); c2=np.where(sw[:,None],a,c).astype(np.uint64); p0=np.where(sw,pb,pa).astype(np.uint64); p1=np.where(sw,pa,pb).astype(np.uint64); ix=np.where(sw[:,None],15-ix,ix).astype(np.uint64)
        L=np.full(n,1<<6,np.uint64); sh=7
        for ch in range(3): L|=a2[:,ch]<<np.uint64(sh); sh+=7; L|=c2[:,ch]<<np.uint64(sh); sh+=7
        L|=np.uint64(127)<<np.uint64(49); L|=np.uint64(127)<<np.uint64(56); L|=p0<<np.uint64(63); Hh=p1.copy(); sh=1
        for k in range(16): Hh|=ix[:,k]<<np.uint64(sh); sh+=3 if k==0 else 4
        out[s:s+n,0]=L; out[s:s+n,1]=Hh
    return out.tobytes()
def dds(W,H,data):
    h=struct.pack('<4s7I11I',b'DDS ',124,0x1|0x2|0x4|0x1000|0x80000,H,W,len(data),0,1,*([0]*11))+struct.pack('<2I4s5I',32,4,b'DX10',0,0,0,0,0)+struct.pack('<5I',0x1000,0,0,0,0)+struct.pack('<5I',98,3,0,1,0); assert len(h)==148; return h+data
if __name__=='__main__':
    i=np.asarray(Image.open(sys.argv[1]).convert('RGB')); d=dds(i.shape[1],i.shape[0],enc(i)); open(sys.argv[2],'wb').write(d); x=lzma.compress(d,preset=9|lzma.PRESET_EXTREME,filters=None); open(sys.argv[2]+'.xz','wb').write(x)
    r=np.asarray(Image.open(sys.argv[2]).convert('RGB')).astype(float); print('size',len(d),'packed',len(x),'psnr %.1f'%(10*np.log10(65025/((r-i)**2).mean())),'worst',abs(r-i).max())
