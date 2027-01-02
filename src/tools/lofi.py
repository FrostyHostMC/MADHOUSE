# Original background music for MADHOUSE: every note and sound is made here, nothing is sampled. StoneByte 2026
import numpy as np,sys
from scipy.signal import butter,sosfilt
SR=44100
def lp(x,f,o=2): return sosfilt(butter(o,f/(SR/2),output='sos'),x,axis=0)
def hp(x,f,o=2): return sosfilt(butter(o,f/(SR/2),'high',output='sos'),x,axis=0)
mf=lambda m:440*2**((m-69)/12)
def keys(m,d,v,wob):
    t=np.arange(int((d+.9)*SR))/SR; f=mf(m)*(1+.0022*np.sin(2*np.pi*.55*t+wob)); p=2*np.pi*np.cumsum(f)/SR
    a=np.sin(p+1.1*v*np.exp(-t*3.2)*np.sin(p))+.12*np.exp(-t*9)*np.sin(7*p)+.18*np.sin(2*p)*np.exp(-t*2)
    e=np.minimum(t/.006,1)*np.exp(-t*(.75+m/120)); r=np.clip((d+.9-t)/.9,0,1); e*=np.minimum(1,r*1.6); return a*e*v
def bass(m,d,v): t=np.arange(int(d*SR))/SR; p=2*np.pi*mf(m)*t; return np.tanh(1.3*(np.sin(p)+.22*np.sin(2*p)))*np.minimum(t/.01,1)*np.minimum(1,(d-t)/.07)*np.exp(-t*.8)*v
def pluck(m,d,v):
    t=np.arange(int((d+.5)*SR))/SR; p=2*np.pi*mf(m)*(1+.003*np.sin(2*np.pi*4.6*t)*np.minimum(1,t*3))*t; return (np.sin(p)+.3*np.sin(3*p)*np.exp(-t*8))*np.minimum(t/.012,1)*np.exp(-t*2.6)*np.clip((d+.5-t)/.3,0,1)*v
def song(out,bpm,prog,scale,seed,form):
    R=np.random.default_rng(seed); b=60/bpm; sw=.085*b; bars=sum(n for _,n in form); N=int((bars*4*b+2.5)*SR); L=np.zeros((N,2)); D=np.zeros((N,2)); B=np.zeros(N); M=np.zeros((N,2))
    def put(x,t,s,pan=0):
        i=int(t*SR); s=s[:max(0,len(x)-i)]
        if x.ndim==1: x[i:i+len(s)]+=s
        else: x[i:i+len(s),0]+=s*(1-pan)**.5; x[i:i+len(s),1]+=s*(1+pan)**.5
    def kick(v): t=np.arange(int(.28*SR))/SR; return np.sin(2*np.pi*(48*t+ 9*(1-np.exp(-t*30))))*np.exp(-t*13)*v
    def snare(v): t=np.arange(int(.24*SR))/SR; n=R.normal(size=len(t)); return (lp(hp(n,900),5200)*np.exp(-t*19)*.5+np.sin(2*np.pi*185*t)*np.exp(-t*26)*.5)*v
    def hat(v,o=0): t=np.arange(int((.16 if o else .05)*SR))/SR; return lp(hp(R.normal(size=len(t)),6500),11000)*np.exp(-t*(22 if o else 75))*v
    bar=0; motif=None
    for part,n in form:
        for k in range(n):
            T=bar*4*b; root,ch=prog[bar%len(prog)]; hits=[(0,1.75),(2.5,1.3)] if bar%2==0 else [(0,1.2),(1.5,.9),(3,.9)]
            if part=='i': hits=[(0,3.6)]
            for h,d in hits:
                for j,m in enumerate(ch): put(L,T+h*b+.012*j+R.uniform(0,.008),keys(m,d*b,R.uniform(.10,.14),seed+j),(j-2)*.18)
            if part!='i':
                for h,d,o in [(0,1.4,0),(1.5,.45,0),(2.5,1,R.choice([0,7,12])),(3.5,.4,R.choice([-2,0,7]))]: put(B,T+h*b+(sw if h%1 else 0),bass(root+o,d*b,.30))
                for h in ([0,2.5] if bar%4!=3 else [0,1.5,2.5]): put(D,T+h*b+(sw if h%1 else 0),kick(.62))
                for h in (1,3): put(D,T+h*b+.014,snare(.34))
                if bar%4==3: put(D,T+3.75*b,snare(.13))
                for h in np.arange(0,4,.5): put(D,T+h*b+(sw if h%1 else 0)+R.uniform(-.004,.004),hat(R.uniform(.05,.085),h==3.5 and bar%2),.25)
            if part=='b' or (part=='a' and k%4>=2):
                if motif is None or k%4==0: motif=[(h,int(R.integers(0,len(scale)))) for h in sorted(R.choice(np.arange(0,4,.5),4,replace=False))]
                for h,q in motif:
                    q=(q+(k%2))%len(scale); tones=[c%12 for c in ch]; m=scale[q]
                    if h in(0,2): m=min((c for c in scale if c%12 in tones),key=lambda c:abs(c-m),default=m)
                    put(M,T+h*b+(sw if h%1 else 0),pluck(m,.6*b,.10),-.3)
            bar+=1
    def echo(x,d,g,n=4):
        y=x.copy(); k=int(d*SR)
        for i in range(1,n): z=np.zeros_like(x); z[k*i:]=x[:-k*i]*g**i; y+=z[:,::-1] if i%2 else z
        return y
    L=lp(L,2600); L*=(1+.16*np.sin(2*np.pi*.9*np.arange(N)/SR))[:,None]; M=echo(lp(M,3000),.75*b,.38)
    duck=np.ones(N); hitt=np.abs(lp(np.abs(D[:,0]),20)); duck-=.35*np.clip(hitt/(hitt.max()+1e-9),0,1); X=(L+M)*duck[:,None]+lp(B,700)[:,None]*.8+lp(D,7500)*.8
    c=np.zeros(N); ix=R.integers(0,N,int(N/SR*9)); c[ix]=R.uniform(-1,1,len(ix))*R.uniform(0,1,len(ix))**3; X+=(hp(lp(c,6000),900)*.30+lp(R.normal(size=N),1800)*.0035)[:,None]
    rv=np.zeros_like(X); 
    for d,g in ((.031,.2),(.047,.16),(.073,.12),(.109,.08)): k=int(d*SR); rv[k:]+=X[:-k,::-1]*g
    X=np.tanh(1.25*lp(X+lp(rv,2500),8500)); X*=.62/np.abs(X).max(); f=int(.6*SR); X[:f]*=np.linspace(0,1,f)[:,None]; f=int(2.4*SR); X[-f:]*=np.linspace(1,0,f)[:,None]**1.4
    import wave; w=wave.open(out,'wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR); w.writeframes((X*32767).astype('<i2').tobytes()); w.close(); print(out,round(N/SR,1),'s rms',round(float(np.sqrt((X**2).mean())),3),'peak',round(float(np.abs(X).max()),2))
F=[('i',4),('a',8),('b',8),('a',4),('i',2)]
song('lofi1.wav',76,[(38,[60,64,65,69,72]),(43,[59,64,65,69,74]),(36,[59,62,64,67,71]),(33,[60,64,67,71,74])],[72,74,76,79,81,84],11,F)   # Dm9 G13 Cmaj9 Am11
song('lofi2.wav',84,[(41,[60,64,67,69,76]),(40,[59,62,67,71,74]),(38,[60,64,65,69,77]),(36,[59,64,67,71,74])],[69,72,74,76,79,81],29,F)   # Fmaj9 Em9 Dm9 Cmaj7
song('lofi3.wav',70,[(45,[60,64,67,71,76]),(38,[60,65,69,72,76]),(43,[59,62,65,69,76]),(36,[59,62,64,67,74])],[76,79,81,84,86,88],47,F)
