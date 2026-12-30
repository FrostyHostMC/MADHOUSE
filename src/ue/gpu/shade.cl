/* Runs on every pixel just before a frame is shown. Effect maths from SweetFX (MIT, CeeJay.dk). */
#include "../gfx_fx.h"
#ifdef HOST
#define K
#define G
typedef struct{float x,y,z;}f3;
#include <math.h>
#define SQRT sqrtf
#define SINR(x) sinf(x)
#define COSR(x) cosf(x)
#define LOG2(x) log2f(x)
#define EXP2(x) exp2f(x)
#define FLOOR floorf
#else
#define K __constant
#define G __global
typedef struct{float x,y,z;}f3;
float SQRT(float) __asm("llvm.sqrt.f32"); float SINR(float) __asm("llvm.sin.f32"); float COSR(float) __asm("llvm.cos.f32");
float LOG2(float) __asm("llvm.log2.f32"); float EXP2(float) __asm("llvm.exp2.f32"); float FLOOR(float) __asm("llvm.floor.f32");
#endif
#define INL static inline __attribute__((always_inline))
INL float SAT(float x){return x<0.f?0.f:x>1.f?1.f:x;}
INL float ABS(float x){return x<0.f?-x:x;}
INL float FRC(float x){return x-FLOOR(x);}
INL float POW(float a,float b){return a<=0.f?0.f:EXP2(LOG2(a)*b);}
INL f3 F3(float x,float y,float z){f3 r;r.x=x;r.y=y;r.z=z;return r;}
INL f3 MUL(f3 a,float k){return F3(a.x*k,a.y*k,a.z*k);}
/* the table holds four 16-bit values per point; tetrahedral blend, four reads */
INL f3 at(G const unsigned*l,int i){unsigned a=l[i*2],b=l[i*2+1];return F3((float)(a&0xFFFFu),(float)(a>>16),(float)(b&0xFFFFu));}
INL f3 table(G const unsigned*l,f3 c){
  float r=SAT(c.x)*(FX_N-1),g=SAT(c.y)*(FX_N-1),b=SAT(c.z)*(FX_N-1); int x=(int)r,y=(int)g,z=(int)b; if(x>FX_N-2)x=FX_N-2;if(y>FX_N-2)y=FX_N-2;if(z>FX_N-2)z=FX_N-2;
  r-=(float)x;g-=(float)y;b-=(float)z; const int X=1,Y=FX_N,Z=FX_N*FX_N; int o=x+y*Y+z*Z,s1,s2; float w0,w1,w2,w3;
  /* order the three fractions; walk the cube along that path */
  if(r>=g){ if(g>=b){s1=X;s2=X+Y;w1=r;w2=g;w3=b;} else if(r>=b){s1=X;s2=X+Z;w1=r;w2=b;w3=g;} else {s1=Z;s2=Z+X;w1=b;w2=r;w3=g;} }
  else { if(b>=g){s1=Z;s2=Z+Y;w1=b;w2=g;w3=r;} else if(b>=r){s1=Y;s2=Y+Z;w1=g;w2=b;w3=r;} else {s1=Y;s2=Y+X;w1=g;w2=r;w3=b;} }
  w0=1.f-w1; f3 a=at(l,o),p=at(l,o+s1),q=at(l,o+s2),e=at(l,o+X+Y+Z); float t1=w1-w2,t2=w2-w3; const float k=1.f/65535.f;
  return F3((a.x*w0+p.x*t1+q.x*t2+e.x*w3)*k,(a.y*w0+p.y*t1+q.y*t2+e.y*w3)*k,(a.z*w0+p.z*t1+q.z*t2+e.z*w3)*k);
}
INL float pq_dec(float v){float p=POW(v,1.f/78.84375f),n=p-0.8359375f;n=n<0.f?0.f:n;return POW(n/(18.8515625f-18.6875f*p),1.f/0.1593017578f)*10000.f;}
INL float pq_enc(float l){float p=POW(SAT(l*1e-4f),0.1593017578f);return POW((0.8359375f+18.8515625f*p)/(1.f+18.6875f*p),78.84375f);}
/* ---- effects that look at the pixels around a pixel. Copies hold 10 bits per colour, always red first ---- */
#define PTR(lo,hi) ((G unsigned*)(((unsigned long)(hi)<<32)|(lo)))
INL float MAX(float a,float b){return a>b?a:b;}
INL float MIN(float a,float b){return a<b?a:b;}
INL f3 ADD(f3 a,f3 b){return F3(a.x+b.x,a.y+b.y,a.z+b.z);}
INL f3 SUB(f3 a,f3 b){return F3(a.x-b.x,a.y-b.y,a.z-b.z);}
INL f3 MX3(f3 a,f3 b){return F3(MAX(a.x,b.x),MAX(a.y,b.y),MAX(a.z,b.z));}
INL f3 LERP(f3 a,f3 b,float t){return F3(a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t);}
INL f3 SAT3(f3 a){return F3(SAT(a.x),SAT(a.y),SAT(a.z));}
INL float LUM(f3 a){return a.x*.2126f+a.y*.7152f+a.z*.0722f;}
INL f3 UNP(unsigned v){const float k=1.f/1023.f;return F3((float)(v&1023u)*k,(float)(v>>10&1023u)*k,(float)(v>>20&1023u)*k);}
INL unsigned PAK(f3 a){return (unsigned)(SAT(a.x)*1023.f+.5f)|(unsigned)(SAT(a.y)*1023.f+.5f)<<10|(unsigned)(SAT(a.z)*1023.f+.5f)<<20;}
INL f3 PX(G const unsigned*b,int w,int h,int x,int y){x=x<0?0:x>=w?w-1:x;y=y<0?0:y>=h?h-1:y;return UNP(b[y*w+x]);}
INL f3 BL(G const unsigned*b,int w,int h,float x,float y){float fx=FLOOR(x),fy=FLOOR(y);int i=(int)fx,j=(int)fy;fx=x-fx;fy=y-fy;return LERP(LERP(PX(b,w,h,i,j),PX(b,w,h,i+1,j),fx),LERP(PX(b,w,h,i,j+1),PX(b,w,h,i+1,j+1),fx),fy);}
INL f3 LOWAT(K const fx_cb*c,int x,int y){float k=1.f/(float)c->ls;return BL(PTR(c->low_lo,c->low_hi),(int)c->lw,(int)c->lh,((float)x+.5f)*k-.5f,((float)y+.5f)*k-.5f);}
INL float SBW(int i){float t=(float)i;return .082607f*EXP2(-t*t*.02875f);}
INL f3 around(K const fx_cb*c,int x,int y,f3 o){
  G const unsigned*b=PTR(c->src_lo,c->src_hi); int w=(int)c->sw,h=(int)c->sh; unsigned op=c->op; K const float*q=c->q; float X=(float)x,Y=(float)y;
  if(op==NB_LUMA){ float d=q[3],k=q[0]; int pt=(int)q[2]; f3 a;
    if(pt==0){a=MUL(ADD(BL(b,w,h,X+d/3.f,Y+d/3.f),BL(b,w,h,X-d/3.f,Y-d/3.f)),.5f);k*=1.5f;}
    else { float ux=pt==1?.5f*d:pt==2?.4f*d:.5f,uy=pt==1?.5f*d:pt==2?1.2f*d:d; if(pt==2)k*=.51f; if(pt==3)k*=.666f; a=MUL(ADD(ADD(BL(b,w,h,X+ux,Y-uy),BL(b,w,h,X-uy,Y-ux)),ADD(BL(b,w,h,X+uy,Y+ux),BL(b,w,h,X-ux,Y+uy))),.25f); }
    float s=LUM(SUB(o,a))*k,m=q[1]; s=s<-m?-m:s>m?m:s; return SAT3(F3(o.x+s,o.y+s,o.z+s)); }
  if(op==NB_UNSHARP){ float s=(LUM(o)-LUM(LOWAT(c,x,y)))*q[0]; s=s<-q[2]?-q[2]:s>q[1]?q[1]:s; return SAT3(F3(o.x+s,o.y+s,o.z+s)); }
  if(op==NB_CAS){ f3 u=PX(b,w,h,x,y-1),d=PX(b,w,h,x,y+1),l=PX(b,w,h,x-1,y),r=PX(b,w,h,x+1,y); float L=LUM(o),a=LUM(u),e=LUM(d),f=LUM(l),g=LUM(r),mn=MIN(L,MIN(MIN(a,e),MIN(f,g))),mx=MAX(L,MAX(MAX(a,e),MAX(f,g)));
    float k=SQRT(SAT(MIN(mn,1.f-mx)/MAX(mx,1e-4f)))*-(.125f+.075f*SAT(q[1])),n=1.f/(1.f+4.f*k); f3 t=MUL(ADD(o,MUL(ADD(ADD(u,d),ADD(l,r)),k)),n); t=SAT3(LERP(o,t,q[0])); if(q[2]>0.f){ float v=q[2];   /* no halo: stays within what was there already */
#define LIM(c) t.c=MAX(MIN(t.c,MAX(o.c,MAX(MAX(u.c,d.c),MAX(l.c,r.c)))+v),MIN(o.c,MIN(MIN(u.c,d.c),MIN(l.c,r.c)))-v)
      LIM(x);LIM(y);LIM(z);
#undef LIM
    } return SAT3(t); }
  if(op==NB_CA){ f3 a=BL(b,w,h,X+q[0],Y+q[1]),e=BL(b,w,h,X-q[0],Y-q[1]); return LERP(o,F3(a.x,o.y,e.z),q[2]); }
  if(op==NB_FXAA){ float nw=LUM(PX(b,w,h,x-1,y-1)),ne=LUM(PX(b,w,h,x+1,y-1)),sw=LUM(PX(b,w,h,x-1,y+1)),se=LUM(PX(b,w,h,x+1,y+1)),m=LUM(o),mn=MIN(m,MIN(MIN(nw,ne),MIN(sw,se))),mx=MAX(m,MAX(MAX(nw,ne),MAX(sw,se)));
    if(mx-mn<MAX(q[2],mx*q[1]))return o; float dx=-((nw+ne)-(sw+se)),dy=(nw+sw)-(ne+se),rd=MAX((nw+ne+sw+se)*.03125f,.0078125f),ad=MIN(ABS(dx),ABS(dy))+rd; dx=dx/ad;dy=dy/ad;dx=dx<-8.f?-8.f:dx>8.f?8.f:dx;dy=dy<-8.f?-8.f:dy>8.f?8.f:dy;
    f3 A=MUL(ADD(BL(b,w,h,X-dx/6.f,Y-dy/6.f),BL(b,w,h,X+dx/6.f,Y+dy/6.f)),.5f),B=ADD(MUL(A,.5f),MUL(ADD(BL(b,w,h,X-dx*.5f,Y-dy*.5f),BL(b,w,h,X+dx*.5f,Y+dy*.5f)),.25f)); float lb=LUM(B); f3 t=lb<mn||lb>mx?A:B; return LERP(o,t,.4f+.6f*SAT(q[0])); }
  if(op==NB_SURF){ int R=(int)q[0]; f3 s=o; float z=1.f; for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++){ if(!i&&!j)continue; float k=(float)R*.5f*q[1]; f3 a=BL(b,w,h,X+(float)i*k,Y+(float)j*k),d=SUB(o,a); float f=1.f+(d.x*d.x+d.y*d.y+d.z*d.z)/q[2],g=1.f/(f*f*f*f*f)*EXP2(-(float)(i*i+j*j)*.36f); s=ADD(s,MUL(a,g));z+=g; } return LERP(o,MUL(s,1.f/z),q[3]); }
  if(op==NB_EMBOSS){ float d=q[0]; f3 a=BL(b,w,h,X-d,Y-d),e=BL(b,w,h,X+d,Y+d); float s=(LUM(e)-LUM(a))*q[1]*.5f,m=q[2]; s=s<-m?-m:s>m?m:s; return SAT3(MUL(o,1.f+s)); }
  if(op==NB_DEBAND){ float s=FRC(SINR(X*12.9898f*.01f+Y*78.233f*.01f+c->time*.001f)*43758.5453f),R=q[0]*s,a=6.2831853f*FRC(s*57.3f),ex=COSR(a)*R,ey=SINR(a)*R; f3 A=PX(b,w,h,x+(int)ex,y+(int)ey),B=PX(b,w,h,x-(int)ex,y-(int)ey),C=PX(b,w,h,x-(int)ey,y+(int)ex),D=PX(b,w,h,x+(int)ey,y-(int)ex),m=MUL(ADD(ADD(A,B),ADD(C,D)),.25f);
    float t=q[1],n=(s-.5f)/255.f; f3 r=o; if(ABS(m.x-o.x)<t&&ABS(A.x-o.x)<t&&ABS(B.x-o.x)<t)r.x=m.x+n; if(ABS(m.y-o.y)<t&&ABS(A.y-o.y)<t&&ABS(B.y-o.y)<t)r.y=m.y+n; if(ABS(m.z-o.z)<t&&ABS(A.z-o.z)<t&&ABS(B.z-o.z)<t)r.z=m.z+n; return SAT3(r); }
  if(op==NB_HDR){ f3 s=F3(0.f,0.f,0.f),t=s; for(int i=0;i<8;i++){ float ax=i==0||i==2?1.5f:i==1||i==3?-1.5f:i==6?-2.5f:i==7?2.5f:0.f,ay=i<2?-1.5f:i<4?1.5f:i==4?-2.5f:i==5?2.5f:0.f; s=ADD(s,BL(b,w,h,X+ax*q[1],Y+ay*q[1]));t=ADD(t,BL(b,w,h,X+ax*q[2],Y+ay*q[2])); }
    f3 H=MUL(ADD(o,SUB(MUL(t,.01f),MUL(s,.005f))),q[2]-q[1]),B=ADD(H,o); return SAT3(F3(POW(ABS(B.x),q[0])+H.x,POW(ABS(B.y),q[0])+H.y,POW(ABS(B.z),q[0])+H.z)); }
  if(op==NB_SBLOOM){ f3 t=LOWAT(c,x,y); float a=q[0],k=q[1]/(1.f-MIN(.999f,a)); t=F3(SAT(MAX(t.x-o.x-a,0.f)*k),SAT(MAX(t.y-o.y-a,0.f)*k),SAT(MAX(t.z-o.z-a,0.f)*k)); return F3(1.f-(1.f-o.x)*(1.f-t.x),1.f-(1.f-o.y)*(1.f-t.y),1.f-(1.f-o.z)*(1.f-t.z)); }
  if(op==NB_GBLOOM){ f3 t=LOWAT(c,x,y); float g=(t.x+t.y+t.z)*.333333f; t=SAT3(LERP(F3(g,g,g),t,q[1])); return LERP(o,F3(1.f-(1.f-o.x)*(1.f-t.x),1.f-(1.f-o.y)*(1.f-t.y),1.f-(1.f-o.z)*(1.f-t.z)),q[0]); }
  if(op==NB_BLUR) return LERP(o,LOWAT(c,x,y),q[0]);
  if(op==NB_CLARITY){ float L=LUM(o),s=.5f+(L-LUM(LOWAT(c,x,y)))*.5f; s=s<.5f?.5f+(s-.5f)*q[1]*2.f:.5f+(s-.5f)*q[2]*2.f; float n=s<.5f?2.f*L*s+L*L*(1.f-2.f*s):2.f*L*(1.f-s)+SQRT(L)*(2.f*s-1.f),k=L>1e-4f?n/L:1.f; return SAT3(LERP(o,MUL(o,k),q[0])); }
  if(op==NB_TILT){ float u=(X+.5f)/(float)w-.5f,v=(Y+.5f)/(float)h-.5f,d=ABS(u*q[0]+v*q[1]-q[2]); return LERP(o,LOWAT(c,x,y),SAT(POW(SAT(d*2.f),q[3]))); }
  float k=(float)w/(float)c->w,cx=(X+.5f)*k-.5f,cy=(Y+.5f)*((float)h/(float)c->h)-.5f;
  if(op==LO_SBH||op==LO_SBV){ f3 t=MUL(BL(b,w,h,cx,cy),SBW(0)); float dx=op==LO_SBH?q[0]:0.f,dy=op==LO_SBV?q[0]:0.f; for(int i=1;i<11;i++){float f=(float)i;t=ADD(t,MUL(MX3(t,MX3(BL(b,w,h,cx+f*dx,cy+f*dy),BL(b,w,h,cx-f*dx,cy-f*dy))),SBW(i)));} return SAT3(t); }
  if(op==LO_GH||op==LO_GV){ f3 s=F3(0.f,0.f,0.f); float z=0.f,st=q[0]*.2f,dx=op==LO_GH?st*k:0.f,dy=op==LO_GV?st:0.f; int m=(int)q[1];
    for(int i=-12;i<=12;i++){ float f=(float)i,g=EXP2(-f*f*.02885f); f3 a=BL(b,w,h,cx+f*dx,cy+f*dy); if(op==LO_GH){ if(m==1){float t2=1.f/(q[2]*q[2]);a=SAT3(F3((a.x*(1.f+a.x*t2)*q[3]-5.f)*q[4],(a.y*(1.f+a.y*t2)*q[3]-5.f)*q[5],(a.z*(1.f+a.z*t2)*q[3]-5.f)*q[6]));} else if(m==2){float n=MAX(MAX(a.x,MAX(a.y,a.z))-q[2],0.f)*q[3];a=SAT3(MUL(a,n));} } s=ADD(s,MUL(a,g));z+=g; }
    return MUL(s,1.f/z); }
  return o;
}
/* the frame counter: 5x7 letters, two halves of 20 and 15 dots. 1-10 are the digits, 11 F, 12 P, 13 S, 0 a gap */
INL unsigned glyph(unsigned k,int lo){
#define GL(n,a,b) if(k==n)return lo?b:a;
  GL(1,0x74675,0x662e) GL(2,0x23084,0x108e) GL(3,0x74422,0x111f) GL(4,0xf8882,0x62e) GL(5,0x11952,0x7c42) GL(6,0xfc3c1,0x62e) GL(7,0x3221e,0x462e) GL(8,0xf8444,0x2108) GL(9,0x7462e,0x462e) GL(10,0x7462f,0x44c) GL(11,0xfc21e,0x4210) GL(12,0xf463e,0x4210) GL(13,0x7c20e,0x43e)
#undef GL
  return 0; }
INL int dot(unsigned k,int x,int y){ if(x<0||x>4||y<0||y>6)return 0; return y<4?(int)(glyph(k,0)>>(19-y*5-x)&1u):(int)(glyph(k,1)>>(14-(y-4)*5-x)&1u); }
INL f3 shade3_(K const fx_cb*c,unsigned px,unsigned py,f3 in);
/* a mod's menu, drawn by the CPU at its own size and stretched to the screen */
INL f3 over(K const fx_cb*c,unsigned px,unsigned py,f3 o){
  G const unsigned*b=PTR(c->ov_lo,c->ov_hi); int w=(int)c->ow,h=(int)c->oh; float x=((float)px+.5f)*c->iw*(float)w-.5f,y=((float)py+.5f)*c->ih*(float)h-.5f; x=x<0.f?0.f:x;y=y<0.f?0.f:y; int i=(int)x,j=(int)y; float fx=x-(float)i,fy=y-(float)j; if(i>w-1)i=w-1; if(j>h-1)j=h-1; int i1=i+1<w?i+1:i,j1=j+1<h?j+1:j;
  unsigned p[4]; p[0]=b[j*w+i];p[1]=b[j*w+i1];p[2]=b[j1*w+i];p[3]=b[j1*w+i1]; if(!(p[0]|p[1]|p[2]|p[3]))return o; float r=0.f,g=0.f,l=0.f,a=0.f;
  for(int k=0;k<4;k++){ float q=((k&1)?fx:1.f-fx)*((k&2)?fy:1.f-fy)*(1.f/255.f); r+=(float)(p[k]&255u)*q;g+=(float)(p[k]>>8&255u)*q;l+=(float)(p[k]>>16&255u)*q;a+=(float)(p[k]>>24)*q; }
  float t=(c->flags&FXF_HDR)?.6f:1.f; a=1.f-SAT(a); return F3(o.x*a+r*t,o.y*a+g*t,o.z*a+l*t); }
INL f3 shade3(K const fx_cb*c,unsigned px,unsigned py,f3 in){
  f3 o=shade3_(c,px,py,in); if(c->ow)o=over(c,px,py,o); if(!c->hud)return o; int s=(int)c->hs,x=(int)px-(int)c->hx,y=(int)py-(int)c->hy; if(x<-s||y<-s||x>=37*s||y>=9*s)return o; int X=(x+s)/s-1,Y=(y+s)/s-1,w=0,e=0;
  for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){ int a=X+i,q=a<0?-1:a/6; if(q<0||q>5)continue; int d=dot(c->hud>>(20-q*4)&15u,a-q*6,Y+j); if(!i&&!j)w=d; e|=d; }
  float t=(c->flags&FXF_HDR)?.6f:1.f; return w?LERP(o,F3(t,t,t),.72f):e?MUL(o,.5f):o; }   /* see-through white with a soft dark edge */
INL f3 shade3_(K const fx_cb*c,unsigned px,unsigned py,f3 in){
  if(c->op){ f3 a=around(c,(int)px,(int)py,in); in=c->op>=LO_SBH?a:LERP(in,a,c->mix); }
  if(!c->n)return in;
  f3 col=in; float sc=1.f; float u=((float)px+.5f)*c->iw,v=((float)py+.5f)*c->ih; int hdr=(c->flags&FXF_HDR)!=0;
  if(hdr){ col=F3(pq_dec(in.x)*.005f,pq_dec(in.y)*.005f,pq_dec(in.z)*.005f); float m=col.x>col.y?col.x:col.y;m=m>col.z?m:col.z; sc=m>1.f?m:1.f; col=F3(POW(col.x/sc,1.f/2.2f),POW(col.y/sc,1.f/2.2f),POW(col.z/sc,1.f/2.2f)); }
  f3 base=col; G const unsigned*luts=(G const unsigned*)(((unsigned long)c->lut_hi<<32)|c->lut_lo);
  for(unsigned i=0;i<FX_STAGES&&i<c->n;i++){ K const fx_stage*s=&c->s[i]; unsigned t=s->type;
    if(t==ST_LUT) col=table(luts+s->lut*(FX_LUT_BYTES/4),col);
    else if(t==ST_GRAIN){ /* p: intensity, variance, mean, snr */
      float il=1.f-(col.x+col.y+col.z)*(1.f/3.f),tm=c->time*0.0022337f,seed=u*12.9898f+v*78.233f; float n1=FRC(SINR(seed)*43758.5453f+tm),n2=FRC(COSR(seed)*53758.5453f-tm);
      float stn=s->p[3]!=0.f?POW(ABS(il),s->p[3]):1.f,var=s->p[1]*s->p[1]*stn; n1=n1<0.0001f?0.0001f:n1; float r=SQRT(-LOG2(n1)*0.69314718f),g=var*r*COSR(6.2831853f*n2)+s->p[2];
      col=MUL(col,1.f+s->p[0]-2.f*s->p[0]*g);
    } else if(t==ST_VIGNETTE){ /* p: type, ratio, radius, amount, slope, cx, cy */
      int ty=(int)s->p[0]; float asp=(float)c->w*c->ih,k; float qx=u-u*u,qy=v-v*v,ax=ABS(u-.5f),ay=ABS(v-.5f);
      if(ty==0){float dx=(u-s->p[5])*asp/s->p[2],dy=(v-s->p[6])*s->p[1]/s->p[2];k=1.f+POW(dx*dx+dy*dy,s->p[4]*.5f)*s->p[3];}
      else if(ty==1)k=SAT((asp*asp*s->p[1]*qx+qy)*4.f); else if(ty==2)k=SAT(qx*qy*100.f);
      else if(ty==6)k=SAT((qx+qy)*4.f);
      else {float tc=SAT(-2.f*ax*ay+ax+ay-.495f)-(ty==4?.0002f:0.f),a=1.f-tc*200.f;a*=a;k=a*a+(ty==4?0.f:.25f);}
      col=MUL(col,k<0.f?0.f:k);
    } else if(t==ST_BORDER){ /* p: width x, width y, ratio, r, g, b */
      float bx=s->p[0],by=s->p[1]; if(bx==-by){float a=(float)c->w*c->ih;if(a<s->p[2])by=((float)c->h-(float)c->w/s->p[2])*.5f;else{bx=((float)c->w-(float)c->h*s->p[2])*.5f;by=0.f;}}
      bx*=c->iw;by*=c->ih; if(!((u-u*u)-(bx-bx*bx)>0.f&&(v-v*v)-(by-by*by)>0.f))col=F3(s->p[3],s->p[4],s->p[5]);
    }
    col=F3(SAT(col.x),SAT(col.y),SAT(col.z));
  }
  float m=c->mix; col=F3(base.x+(col.x-base.x)*m,base.y+(col.y-base.y)*m,base.z+(col.z-base.z)*m);
  if(hdr) col=F3(pq_enc(POW(col.x,2.2f)*sc*200.f),pq_enc(POW(col.y,2.2f)*sc*200.f),pq_enc(POW(col.z,2.2f)*sc*200.f));
  return col;
}
#ifndef HOST
typedef float float4 __attribute__((ext_vector_type(4)));
__attribute__((always_inline)) float4 shade(K const unsigned char*d,unsigned px,unsigned py,float4 in){
  K const fx_cb*c=(K const fx_cb*)(d+FX_CB); int bgr=(c->flags&FXF_BGR)!=0,sw=bgr&&!c->src,so=bgr&&!c->dst; f3 a=sw?F3(in.z,in.y,in.x):F3(in.x,in.y,in.z); a=shade3(c,px,py,a);
  float4 o; o.x=so?a.z:a.x;o.y=a.y;o.z=so?a.x:a.z;o.w=in.w; return o;
}
__attribute__((always_inline)) float4 fx_read(K const unsigned char*d,unsigned x,unsigned y){ K const fx_cb*c=(K const fx_cb*)(d+FX_CB); float4 o; if(c->op>=LO_SBH){o.x=0.f;o.y=0.f;o.z=0.f;o.w=1.f;return o;} f3 a=UNP(PTR(c->src_lo,c->src_hi)[y*c->sw+x]); o.x=a.x;o.y=a.y;o.z=a.z;o.w=1.f; return o; }
__attribute__((always_inline)) void fx_write(K const unsigned char*d,unsigned x,unsigned y,float4 v){ K const fx_cb*c=(K const fx_cb*)(d+FX_CB); f3 a; a.x=v.x;a.y=v.y;a.z=v.z; PTR(c->dst_lo,c->dst_hi)[y*c->w+x]=PAK(a); }
#endif
