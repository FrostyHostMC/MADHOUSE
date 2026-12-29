// Path tracer for the MADHOUSE dashboard art: a revolver cylinder hangs behind the house like a moon, light coming through its chambers.
// Based on rt.c: a black, twin-gabled house that is also an M, lit from behind and through its keyhole.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <pthread.h>
typedef struct{float x,y,z;}v;
static inline v V(float x,float y,float z){v r={x,y,z};return r;}
static inline v add(v a,v b){return V(a.x+b.x,a.y+b.y,a.z+b.z);} static inline v sub(v a,v b){return V(a.x-b.x,a.y-b.y,a.z-b.z);}
static inline v mul(v a,float s){return V(a.x*s,a.y*s,a.z*s);} static inline v had(v a,v b){return V(a.x*b.x,a.y*b.y,a.z*b.z);}
static inline float dot(v a,v b){return a.x*b.x+a.y*b.y+a.z*b.z;} static inline float len(v a){return sqrtf(dot(a,a));} static inline v nrm(v a){return mul(a,1.f/len(a));}
static inline v crs(v a,v b){return V(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
static __thread uint32_t S; static inline float R(){S^=S<<13;S^=S>>17;S^=S<<5;return (S>>8)*(1.f/16777216.f);}
static const float PX[]={-1.06,-1.06,-.60,0.02,.50,1.06,1.06},PY[]={0,1.52,2.22,1.36,2.52,1.62,0};
static inline float poly(float x,float y){float d=1e9;int s=1;for(int i=0,j=6;i<7;j=i++){float ex=PX[j]-PX[i],ey=PY[j]-PY[i],wx=x-PX[i],wy=y-PY[i];float t=(wx*ex+wy*ey)/(ex*ex+ey*ey);t=t<0?0:t>1?1:t;float bx=wx-ex*t,by=wy-ey*t,q=bx*bx+by*by;if(q<d)d=q;int a=y>=PY[i],b=y<PY[j],c=ex*wy>ey*wx;if((a&&b&&c)||(!a&&!b&&!c))s=-s;}return s*sqrtf(d);}
static float KY=.80;                                       // keyhole centre
static inline float keyhole(float x,float y){y-=KY;float c=hypotf(x,y)-.155f;float yy=-y;float w=.052f+.052f*(yy/.42f);float b=fmaxf(fabsf(x)-w,fmaxf(-yy,yy-.42f));return fminf(c,b);}
static inline float house(v p){
  float bx=fmaxf(fabsf(p.x)-1.2f,fmaxf(p.y-2.65f,fabsf(p.z)-.5f)); if(bx>.35f)return bx;
  float d=poly(p.x,p.y),z=p.z,m=1e9; static const float T[]={.36,.27,.18,.10};
  for(int k=0;k<4;k++){float hi=d+.115f*k,lo=k<3?-(d+.115f*(k+1)-.012f):-1e9f;float a=fmaxf(hi,lo),b=fabsf(z)-T[k];float q=fminf(fmaxf(a,b),0)+hypotf(fmaxf(a,0),fmaxf(b,0))-.012f;if(q<m)m=q;}
  float kh=keyhole(p.x,p.y); float rim=fmaxf(fmaxf(kh-.045f,fabsf(z)-.185f),-kh); if(rim<m)m=rim;
  return fmaxf(m,-kh)*.92f;}
static v GC={.25,2.95,3.2}; static float GR=2.95f,GA=.20f;                    // cylinder: centre, radius, turn
static inline float gun(v p){
  float x=p.x-GC.x,y=p.y-GC.y,z=p.z-GC.z,r=hypotf(x,y); float bb=fmaxf(r-GR,fabsf(z)-.62f); if(bb>.4f)return bb-.05f;
  float a=r-GR+.05f,b=fabsf(z)-.55f; float d=fminf(fmaxf(a,b),0)+hypotf(fmaxf(a,0),fmaxf(b,0))-.05f;
  float ring=fmaxf(fabsf(r-GR*.985f)-.02f,-1);(void)ring;
  float t=atan2f(y,x)-GA,s6=1.0471976f; float k=roundf(t/s6)*s6+GA,cx=cosf(k)*GR*.615f,cy=sinf(k)*GR*.615f; float h=hypotf(x-cx,y-cy);
  float cham=h-GR*.218f; d=fmaxf(d,-cham);                                        // six chambers
  float sink=fmaxf(h-GR*.262f,-(fabsf(z)-.49f)); d=fmaxf(d,-sink);                 // stepped rims
  float k2=(floorf(t/s6)+.5f)*s6+GA,fx=cosf(k2)*GR*1.10f,fy=sinf(k2)*GR*1.10f; float fl=hypotf(x-fx,y-fy)-GR*.205f; d=fmaxf(d,-fl);   // flutes
  float g=fmaxf(fabsf(r-GR*.30f)-.018f,-(fabsf(z)-.515f)); d=fmaxf(d,-g);          // engraved ring
  float pin=r-GR*.085f; d=fmaxf(d,-pin); return d*.8f;}
static inline float world(v p){float a=house(p),b=gun(p);return a<b?a:b;}
static float hsh(int x,int y){uint32_t h=x*374761393u+y*668265263u;h=(h^(h>>13))*1274126177u;return ((h^(h>>16))&0xffffff)/16777216.f;}
static float ns(float x,float y){int i=floorf(x),j=floorf(y);float u=x-i,w=y-j;u=u*u*(3-2*u);w=w*w*(3-2*w);return (hsh(i,j)*(1-u)+hsh(i+1,j)*u)*(1-w)+(hsh(i,j+1)*(1-u)+hsh(i+1,j+1)*u)*w;}
static float fbm(float x,float y){float s=0,a=.5;for(int i=0;i<5;i++){s+=a*ns(x,y);x=x*2.03f+7;y=y*2.03f+3;a*=.5f;}return s;}
static int march(v o,v d,float mx,float*t){ // house only; floor is analytic
  float s=0; for(int i=0;i<190;i++){float h=world(add(o,mul(d,s)));if(h<.0009f+s*.00008f){*t=s;return 1;}s+=h;if(s>mx)return 0;}return 0;}
static int blocked(v a,v b){v d=sub(b,a);float l=len(d);d=mul(d,1/l);float t;return march(add(a,mul(d,.004f)),d,l-.01f,&t);}
static v hn(v p){float e=.0015f;return nrm(V(world(V(p.x+e,p.y,p.z))-world(V(p.x-e,p.y,p.z)),world(V(p.x,p.y+e,p.z))-world(V(p.x,p.y-e,p.z)),world(V(p.x,p.y,p.z+e))-world(V(p.x,p.y,p.z-e))));}
// lights: big violet glow behind, white-violet core behind keyhole, soft strips in front
typedef struct{v p,c;float r;}lt; static lt L[]={{{.25,2.95,5.2},{330,140,640},.35},{{0,.82,.95},{20,13,33},.07},{{-4.6,5.2,1.2},{20,8,42},.5},{{5.6,4.6,.4},{26,9,58},.6},{{-2.2,5.4,-4.6},{13,9,24},1.0}}; static int NL=5; static float FOG=.085;
static v rnds(){for(;;){v p=V(R()*2-1,R()*2-1,R()*2-1);float d=dot(p,p);if(d<1&&d>.001f)return nrm(p);}}
static v scat(v o,v d,float mx){ // single scatter, equiangular
  v s=V(0,0,0); for(int i=0;i<2;i++){v lp=add(L[i].p,mul(rnds(),L[i].r));float dl=dot(sub(lp,o),d);v c=add(o,mul(d,dl));float D=fmaxf(len(sub(c,lp)),.02f);float a=atanf(-dl/D),b=atanf((mx-dl)/D),u=R();float tt=D*tanf(a+(b-a)*u);float t=dl+tt;v p=add(o,mul(d,t));if(p.y<0)continue;float pdf=D/((b-a)*(D*D+tt*tt));if(blocked(p,lp))continue;v q=sub(lp,p);float r2=dot(q,q)+.004f;
    float den=FOG*(.45f+1.1f*fbm(p.x*1.1f+p.z*.6f+3,p.y*1.5f+p.z*.4f))*expf(-p.y*.22f);float co=dot(mul(q,1/sqrtf(r2)),d),g=.45f,ph=(1-g*g)/powf(1+g*g-2*g*co,1.5f)*.0796f;s=add(s,mul(L[i].c,den*ph/(r2*pdf)*expf(-FOG*.5f*(t+sqrtf(r2)))));}
  return s;}
static v trace(v o,v d){v T=V(1,1,1),C=V(0,0,0);
  for(int b=0;b<4;b++){float th=1e9,tf=1e9;int h=march(o,d,22,&th);if(d.y<-1e-4f)tf=-o.y/d.y;if(!h)th=1e9;float t=fminf(fminf(th,tf),22);C=add(C,had(T,scat(o,d,t)));if(t>=22)break;T=mul(T,expf(-FOG*.5f*t));
    v p=add(o,mul(d,t)),n,alb;float rough,f0;
    if(tf<th){float w=fbm(p.x*1.3f+2,p.z*1.3f+9),fi=fbm(p.x*9,p.z*9);float wet=fminf(1,fmaxf(0,(w-.36f)*5));rough=.035f*wet+(1-wet)*(.22f+.2f*fi);float e=.02f,k=(1-wet)*.05f+.004f;float gx=(fbm(p.x*9+e*9,p.z*9)-fi)/e*k*.35f,gz=(fbm(p.x*9,p.z*9+e*9)-fi)/e*k*.35f;n=nrm(V(-gx,1,-gz));alb=mul(V(.03,.025,.045),.5f+fi);f0=.05f+.05f*wet;}
    else if(gun(p)<house(p)){n=hn(p);if(dot(n,d)>0)n=mul(n,-1);float x=p.x-GC.x,y=p.y-GC.y,r=hypotf(x,y),gr=ns(r*70,atan2f(y,x)*2),sc=fbm(p.x*3+11,p.y*3);rough=.20f+.13f*gr+.12f*sc;alb=V(.018,.015,.03);f0=.30f;}
    else{n=hn(p);if(dot(n,d)>0)n=mul(n,-1);float gr=ns(p.x*60,p.y*60+p.z*40);rough=.24f+.10f*gr;alb=V(.022,.018,.032);f0=.09f;}
    p=add(p,mul(n,.003f));
    for(int i=0;i<NL;i++){v lp=add(L[i].p,mul(rnds(),L[i].r)),q=sub(lp,p);float r2=dot(q,q);v l=mul(q,1/sqrtf(r2));float nl=dot(n,l);if(nl<=0)continue;v hv=nrm(sub(l,d));float nh=fmaxf(dot(n,hv),0),a=rough*rough;a=fmaxf(a,.012f);float dd=nh*nh*(a*a-1)+1;float D=a*a/(3.1416f*dd*dd),F=f0+(1-f0)*powf(1-fmaxf(dot(hv,l),0),5);float sp=fminf(D*F*.25f/fmaxf(-dot(n,d),.15f),60);if(blocked(p,lp))continue;v e=mul(L[i].c,1/r2);C=add(C,had(T,had(e,add(mul(alb,nl*.318f),V(sp,sp,sp)))));}
    float F=f0+(1-f0)*powf(1-fmaxf(-dot(n,d),0),5);T=mul(T,F);if(F<.004f)break;v r=sub(d,mul(n,2*dot(n,d)));d=nrm(add(r,mul(rnds(),rough*rough*1.6f)));if(dot(d,n)<=0)break;o=p;}
  float m=fmaxf(C.x,fmaxf(C.y,C.z));if(m>14)C=mul(C,14/m);return C;}
static int W,H,N;static v eye,fw,rt_,up;static float fv,sx,sy;static float*buf;static int row;static pthread_mutex_t M=PTHREAD_MUTEX_INITIALIZER;
static void*job(void*u){(void)u;for(;;){pthread_mutex_lock(&M);int y=row++;pthread_mutex_unlock(&M);if(y>=H)return 0;S=y*7919u+12345u;for(int k=0;k<9;k++)R();for(int x=0;x<W;x++){v c=V(0,0,0);for(int s=0;s<N;s++){float px=((x+R())/W*2-1)*W/H*fv+sx,py=(1-(y+R())/H*2)*fv+sy;c=add(c,trace(eye,nrm(add(fw,add(mul(rt_,px),mul(up,py))))));}float*o=buf+(y*W+x)*3;o[0]=c.x/N;o[1]=c.y/N;o[2]=c.z/N;}}}
int main(int c,char**a){ // W H spp out ex ey ez tx ty tz fov shiftx shifty
  W=atoi(a[1]);H=atoi(a[2]);N=atoi(a[3]);eye=V(atof(a[5]),atof(a[6]),atof(a[7]));v tg=V(atof(a[8]),atof(a[9]),atof(a[10]));fv=tanf(atof(a[11])*.00872665f);sx=atof(a[12]);sy=atof(a[13]);
  fw=nrm(sub(tg,eye));rt_=nrm(crs(V(0,1,0),fw));up=crs(fw,rt_);buf=malloc(W*H*12);pthread_t t[4];int n=2;for(int i=0;i<n;i++)pthread_create(t+i,0,job,0);for(int i=0;i<n;i++)pthread_join(t[i],0);FILE*f=fopen(a[4],"wb");fwrite(buf,12,W*H,f);fclose(f);return 0;}
