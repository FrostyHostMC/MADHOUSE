# MADHOUSE sounds, made from scratch: a cylinder click, a cylinder spin, a revolver shot. Copyright (C) 2026 StoneByte. GPL-3.0-or-later.
import numpy as np, wave
from scipy.signal import butter, sosfilt, fftconvolve
SR=32000; R=np.random.default_rng(7)
t=lambda n: np.arange(int(n*SR))/SR
def bp(x,a,b,o=2): return sosfilt(butter(o,[a,min(b,SR/2-200)],'band',fs=SR,output='sos'),x)
def lp(x,a,o=2): return sosfilt(butter(o,a,'low',fs=SR,output='sos'),x)
def hp(x,a,o=2): return sosfilt(butter(o,a,'high',fs=SR,output='sos'),x)
def ring(T,fs,d,seed=0):            # small steel part: a few uneven tones that die quickly
    r=np.random.default_rng(seed); x=np.zeros(len(T))
    for k,f in enumerate(fs): x+=np.sin(2*np.pi*f*(1+r.normal(0,.004))*T+r.uniform(0,6))*np.exp(-T/(d/(1+.35*k)))/(1+.45*k)
    return x
def click(pitch=1.,seed=0,hard=1.):  # pawl drops into its notch: a tick, then the heavier stop 7 ms later
    T=t(.075); r=np.random.default_rng(seed); n=r.normal(0,1,len(T))
    a=bp(n,2500*pitch,9000)*np.exp(-T/.0016)*1.1+ring(T,[3150*pitch,4870*pitch,7300*pitch],.007,seed)*.30
    d=int(.007*SR); b=np.zeros(len(T)); T2=T[:len(T)-d]; m=r.normal(0,1,len(T2)); b[d:]=(bp(m,900,4200)*np.exp(-T2/.0032)*.9+ring(T2,[1240*pitch,2210*pitch,3680*pitch],.013,seed+9)*.55+np.sin(2*np.pi*310*T2)*np.exp(-T2/.006)*.5)
    return (a*.55+b)*hard
def room(x,dec,wet,n=.35,seed=3,lo=250,hi=5200):
    T=t(n); r=np.random.default_rng(seed); ir=bp(r.normal(0,1,len(T)),lo,hi)*np.exp(-T/dec); ir[:int(.004*SR)]=0; ir/=np.sqrt((ir**2).sum()); y=fftconvolve(np.concatenate([x,np.zeros(len(T))]),ir)[:len(x)+len(T)]; y*=wet; y[:len(x)]+=x; return y
def fin(x,peak,fade=.02):
    n=int(fade*SR); x=x-x.mean(); x[-n:]*=np.linspace(1,0,n)**2; x[:12]*=np.linspace(0,1,12); return x/np.abs(x).max()*peak
def save(f,x):                       # 48 kHz stereo, the one kind every player takes
    from scipy.signal import resample_poly; x=np.repeat(np.clip(resample_poly(x,3,2),-1,1),2); w=wave.open(f,'wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(48000); w.writeframes((x*32767).astype('<i2').tobytes()); w.close(); print(f,len(x)/SR,'s',len(x)*2+44)
tick=fin(room(click(1.12,1),.012,.12,.05),.50,.015); save('tick.wav',tick)
def spin(gaps,dur,seed=5):
    x=np.zeros(int(dur*SR)); at=0
    for i,g in enumerate(gaps):
        c=click(1.0+.05*np.sin(i*1.7),seed+i,.50+.50*(i==len(gaps)-1)+.12*(i==0)); p=int(at*SR); e=min(len(x),p+len(c)); x[p:e]+=c[:e-p]; at+=g
    T=t(dur); wh=bp(np.random.default_rng(seed).normal(0,1,len(T)),500,2600)*np.exp(-((T-.10)/.13)**2)*.035; return x+wh
sp=fin(room(spin([.026,.029,.034,.042,.054,.072,.0],.42),.02,.16,.07),.55); save('spin.wav',sp)
g=[]; v=.021
for i in range(26): g.append(v); v*=1.063
save('open.wav',fin(room(spin(g+[0],sum(g)+.12,40),.03,.18,.10),.55))
def shot():
    n=.62; T=t(n); r=np.random.default_rng(11); N=lambda: r.normal(0,1,len(T))
    crack=hp(N(),1800)*np.exp(-T/.0055)*2.3                                   # the snap
    blast=lp(bp(N(),120,3800),3800)*(np.exp(-T/.030)*1.15+np.exp(-T/.11)*.32)  # powder
    ph=2*np.pi*np.cumsum(46+150*np.exp(-T/.022))/SR; thump=np.sin(ph)*np.exp(-T/.060)*.62
    act=np.zeros(len(T)); c=click(.85,77); act[int(.0):len(c)]+=c*.25
    x=np.tanh((crack+blast+thump+act)*1.7); y=np.zeros(len(T))
    for d,a in((.047,.22),(.089,.15),(.143,.10)): k=int(d*SR); y[k:]+=lp(x,2400)[:len(T)-k]*a
    x=room(x+y,.13,.42,.36,21,180,3600); return x[:int(.80*SR)]
save('shot.wav',fin(shot(),.80,.25))
