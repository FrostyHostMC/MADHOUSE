import numpy as np,cv2,sys
def grade(f,w,h,out,exp=1.0,den=6,q=90,grain=2.0):
    a=np.fromfile(f,np.float32).reshape(h,w,3)[...,::-1]*exp
    lo=cv2.resize(a,(w//4,h//4),interpolation=cv2.INTER_AREA); b=cv2.GaussianBlur(np.maximum(lo-.6,0),(0,0),w/260)*.35+cv2.GaussianBlur(np.maximum(lo-.6,0),(0,0),w/70)*.16
    a=a+cv2.resize(b,(w,h),interpolation=cv2.INTER_CUBIC)
    a=(a*(2.51*a+.03))/(a*(2.43*a+.59)+.14); i=(np.clip(a,0,1)**(1/2.2)*255).astype(np.uint8)
    if den: i=cv2.fastNlMeansDenoisingColored(i,None,den,den,5,13)
    if grain: r=np.random.default_rng(1); i=np.clip(i.astype(np.int16)+(r.normal(0,grain,(h,w,1))).astype(np.int16),0,255).astype(np.uint8)
    cv2.imwrite(out,i,[cv2.IMWRITE_JPEG_QUALITY,q]) ; return i
if __name__=='__main__': grade(sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),sys.argv[4],float(sys.argv[5]) if len(sys.argv)>5 else 1)
