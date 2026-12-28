import numpy as np,cv2,sys
from post import grade
def fin(f,w,h,out,exp,den,bp=.045,q=88):
    i=grade(f,w,h,'/tmp/g.png',exp,den,grain=0).astype(np.float32)/255
    i=np.clip((i-bp)/(1-bp),0,1); l=i.mean(2,keepdims=True); i=i*(.80+.24*np.clip(l*2.2,0,1)); i=np.clip(i,0,1)
    r=np.random.default_rng(2).normal(0,.0065,(h,w,1)); i=np.clip(i+r,0,1); cv2.imwrite(out,(i*255+.5).astype(np.uint8),[cv2.IMWRITE_JPEG_QUALITY,q])
if __name__=='__main__': a=sys.argv; fin(a[1],int(a[2]),int(a[3]),a[4],float(a[5]),int(a[6]))
