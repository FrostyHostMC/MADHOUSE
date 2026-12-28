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
INL f3 shade3(K const fx_cb*c,unsigned px,unsigned py,f3 in){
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
  K const fx_cb*c=(K const fx_cb*)(d+FX_CB); int sw=(c->flags&FXF_BGR)!=0; f3 a=sw?F3(in.z,in.y,in.x):F3(in.x,in.y,in.z); a=shade3(c,px,py,a);
  float4 o; o.x=sw?a.z:a.x;o.y=a.y;o.z=sw?a.x:a.z;o.w=in.w; return o;
}
#endif
