/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Reads a ReShade preset and prepares it for the shader. Effect maths: SweetFX (MIT, CeeJay.dk and others). */
#include "gfx.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#ifdef HOST
#define HOST_SHADER 1
#endif
typedef float v3[3];
static float sat(float x){return x<0||x!=x?0:x>1?1:x;}
static float mix(float a,float b,float t){return a+(b-a)*t;}
/* ---- ini ---- */
static const char*sec_of(const char*t,const char*sec){size_t n=strlen(sec);for(const char*l=t;l&&*l;l=strchr(l,'\n'),l=l?l+1:0){while(*l==' '||*l=='\t')l++;if(*l=='['&&!strncasecmp(l+1,sec,n)&&l[n+1]==']'){l=strchr(l,'\n');return l?l+1:0;}}return 0;}
static int vals(const char*t,const char*sec,const char*key,float*o,int n){
  const char*l=sec_of(t,sec);size_t k=strlen(key);int got=0; for(;l&&*l&&*l!='[';l=strchr(l,'\n'),l=l?l+1:0){ if(strncasecmp(l,key,k)||l[k]!='=')continue; const char*s=l+k+1; for(;got<n;got++){char*e;if(!strncasecmp(s,"true",4)||!strncasecmp(s,"false",5)){o[got]=(*s|32)=='t';got++;break;}float f=strtof(s,&e);if(e==s)break;if(f==f&&f>-1e6f&&f<1e6f)o[got]=f;s=e;while(*s==' ')s++;if(*s!=',')  {got++;break;}s++;} return got;} return 0;
}
/* ---- colour effects, each on one colour ---- */
enum{F_CURVES,F_DPX,F_TECHNI,F_TECHNI2,F_VIBR,F_LGG,F_LEVELS,F_TINT,F_TONEMAP,F_MONO,F_MATRIX,F_FILMIC,F_LIGHT,F_SELECT,F_TABLE};
/* the colour table that came with the preset */
static uint8_t*tb_;static int tn_;
static void table_read(const char*ini){ free(tb_);tb_=0;tn_=0; const char*q=strstr(ini,"[madhouse.lut]"),*d=q?strstr(q,"\nD="):0; int n=q&&strstr(q,"N=")?atoi(strstr(q,"N=")+2):0; if(!d||n<2||n>64)return; d+=3; size_t c=(size_t)n*n*n; if(strnlen(d,c*4)<c*4||!(tb_=malloc(c*3)))return; for(size_t i=0;i<c;i++){uint32_t v=0;for(int j=0;j<4;j++)v=v<<6|((uint32_t)(d[i*4+j]-48)&63);tb_[i*3]=(uint8_t)(v>>16);tb_[i*3+1]=(uint8_t)(v>>8);tb_[i*3+2]=(uint8_t)v;} tn_=n; }
typedef struct{int k;float a[104];}cfx;
static float curve1(float x,int f){
  switch(f){case 0:x=sinf(1.57079635f*x);return x*x;case 1:x-=.5f;return x/(.5f+fabsf(x))+.5f;case 2:return x*x*(3-2*x);case 3:{float e=expf(6*x);return(1.0524f*e-1.05248f)/(e+20.0855f);}
  case 4:return x*(x*(1.5f-x)+.5f);case 5:return x*x*x*(x*(x*6-15)+10);case 6:x-=.5f;return x/(fabsf(x)*1.25f+.375f)+.5f;case 7:return(x*(x*(x*(x*(x*(x*(1.6f*x-7.2f)+10.8f)-4.2f)-3.6f)+2.7f)-1.8f)+2.7f)*x*x;
  case 8:return -.5f*(x*2-1)*(fabsf(x*2-1)-2)+.5f;case 9:{float s=x<=.5f?1:0,h=s-.5f,q=x+h,r=-q*q+q;return fabsf(s-sqrtf(r<0?0:r))-h;}default:return x<.5f?x*x*2:(-2*x+4)*x-1;}
}
static const float MONO[17][3]={{.21f,.72f,.07f},{.3333333f,.3333334f,.3333333f},{.18f,.41f,.41f},{.25f,.39f,.36f},{.21f,.40f,.39f},{.20f,.41f,.39f},{.21f,.42f,.37f},{.22f,.42f,.36f},{.31f,.36f,.33f},{.28f,.41f,.31f},{.23f,.37f,.40f},{.33f,.36f,.31f},{.36f,.31f,.33f},{.21f,.42f,.37f},{.24f,.37f,.39f},{.27f,.36f,.37f},{.25f,.35f,.40f}};
/* Selective Color, from prod80's shaders (MIT, Bas Veth) */
static float s_cur(float x){x=x<0?0:x;return x*x*(3-2*x);} static float s_smo(float x){return x*x*x*(x*(x*6-15)+10);}
static void to_hsl(const v3 c,v3 h){ float mx=fmaxf(c[0],fmaxf(c[1],c[2])),mn=fminf(c[0],fminf(c[1],c[2])),d=mx-mn,l=(mx+mn)*.5f; h[0]=0; if(d>1e-7f){h[0]=mx==c[0]?(c[1]-c[2])/d:mx==c[1]?2+(c[2]-c[0])/d:4+(c[0]-c[1])/d;h[0]/=6;if(h[0]<0)h[0]+=1;} h[1]=d/(1-fabsf(2*l-1)+1e-7f);h[2]=l; }
static void from_hsl(const v3 h,v3 c){ float k=(1-fabsf(2*h[2]-1))*h[1]; float a[3]={sat(fabsf(h[0]*6-3)-1),sat(2-fabsf(h[0]*6-2)),sat(2-fabsf(h[0]*6-4))}; for(int i=0;i<3;i++)c[i]=(a[i]-.5f)*k+h[2]; }
static void selective(const float*a,v3 c){                  /* 15 groups of cyan, magenta, yellow, black, colour, light, light curve; then the method */
  for(int i=0;i<3;i++)c[i]=sat(c[i]); float mn=fminf(c[0],fminf(c[1],c[2])),mx=fmaxf(c[0],fmaxf(c[1],c[2])),md=c[0]+c[1]+c[2]-mn-mx,sc=mx-mn,al=(md-mn)/2,cm=sc/2,sw[15],w[15]; v3 h;to_hsl(c,h);
  for(int i=0;i<12;i++){float o=i/12.f;sw[i]=s_cur(1-fabsf((h[0]-o)*6));if(i<2)sw[i]+=s_cur(1-fabsf((h[0]-o-1)*6));if(i==11)sw[i]+=s_cur(1-fabsf((h[0]+1/12.f)*6));w[i]=sw[i]*(i&1?al:i%4?cm:sc);} sw[12]=w[12]=s_smo(mn);sw[13]=w[13]=1-s_smo(mx);sw[14]=w[14]=1-s_smo(sc);
  for(int g=0;g<15;g++)for(int i=0;i<3;i++){const float*q=a+g*7;float v=((-1-q[i])*q[3]-q[i])*(1-c[i]*a[103]);v=v<-c[i]?-c[i]:v>1-c[i]?1-c[i]:v;c[i]+=v*w[g];}
  for(int g=0;g<15;g++){float k=a[g*7+4];if(k==0)continue;float cs=fmaxf(c[0],fmaxf(c[1],c[2]))-fminf(c[0],fminf(c[1],c[2])),m=.333333f*(c[0]+c[1]+c[2]),z=1+sw[g]*k*(k>0?1-cs:1);for(int i=0;i<3;i++)c[i]=sat(mix(m,c[i],z));}
  for(int g=0;g<12;g++){float li=a[g*7+5],cu=a[g*7+6];if(li==0&&cu==0)continue;float cs=fmaxf(c[0],fmaxf(c[1],c[2]))-fminf(c[0],fminf(c[1],c[2]));v3 t,o;to_hsl(c,t);t[2]=sat(t[2]*(1+li));float s=t[2]<.5f?-1:t[2]>.5f?1:0,u=(1+s)/2,x=2*(u-s*t[2]);t[2]=u-.5f*s*powf(x<0?0:x,fmaxf(cu,.001f)+1);from_hsl(t,o);for(int i=0;i<3;i++)c[i]=mix(c[i],o[i],sw[g]*s_smo(cs));} }
static void colour(const cfx*f,v3 c){
  const float*a=f->a;v3 o;
  switch(f->k){
  case F_CURVES:{int m=(int)a[0],fm=(int)a[1];float bl=a[2]*(fm==4?2:fm==9?.5f:1),l=.2126f*c[0]+.7152f*c[1]+.0722f*c[2]; if(m==0){float d=mix(l,curve1(l,fm),bl)-l;for(int i=0;i<3;i++)c[i]+=d;}else for(int i=0;i<3;i++){float x=m==1?l+curve1((c[i]-l)*.5f+.5f,fm)*2-1:curve1(c[i],fm);c[i]=mix(c[i],x,bl);}break;}
  case F_DPX:{static const float R[9]={2.67147117f,-1.26723606f,-.4109956f,-1.02510703f,1.98409116f,.04395025f,.06100095f,-.22367075f,1.15902104f},X[9]={.50030338f,.33809757f,.16458978f,.25796889f,.67619526f,.06583585f,.02345179f,.11269927f,.86683967f};
    v3 b,t;float v=1e-6f;for(int i=0;i<3;i++){float x=c[i]*(1-a[6])+.5f*a[6],bt=1/(1+expf(a[i]/2)),q=1-2*bt;b[i]=1/(1+expf(-a[i]*(x-a[3+i])))/q-bt/q;if(b[i]>v)v=b[i];}
    for(int i=0;i<3;i++)b[i]=powf(fabsf(b[i]/v),1/a[8])*v; for(int i=0;i<3;i++)t[i]=X[i*3]*b[0]+X[i*3+1]*b[1]+X[i*3+2]*b[2]; float l=.3f*t[0]+.59f*t[1]+.11f*t[2];for(int i=0;i<3;i++)t[i]=(1-a[7])*l+a[7]*t[i]; for(int i=0;i<3;i++)c[i]=mix(c[i],R[i*3]*t[0]+R[i*3+1]*t[1]+R[i*3+2]*t[2],a[9]);break;}
  case F_TECHNI:{float r=1/(a[1]*a[0]),g=1/(a[2]*a[0]),b=1/(a[3]*a[0]),x=(1.05f*c[0]+.62f*c[1])*r,y=(.3f*c[0]+c[1])*g,z=(c[0]+1.05f*c[2])*b; static const float C[3]={0,1.3f,1},M[3]={1,0,1.05f},Y[3]={1.6f,1.6f,.05f};for(int i=0;i<3;i++)c[i]=mix(c[i],(x+C[i])*(y+M[i])*(z+Y[i]),a[4]);break;}
  case F_TECHNI2:{v3 t,q;for(int i=0;i<3;i++)c[i]=sat(c[i]); for(int i=0;i<3;i++)t[i]=1-c[i]; float g1[3]={t[1],t[0],t[1]},b1[3]={t[2],t[2],t[0]};for(int i=0;i<3;i++){q[i]=c[i]*g1[i]*b1[i];t[i]=q[i]*a[i];q[i]*=a[3];} float g2[3]={t[1],t[0],t[1]},b2[3]={t[2],t[2],t[0]};for(int i=0;i<3;i++)c[i]=mix(c[i],c[i]-g2[i]+q[i]-b2[i],a[5]); float l=.333f*(c[0]+c[1]+c[2]);for(int i=0;i<3;i++)c[i]=mix(l,c[i],a[4]);break;}
  case F_VIBR:{float l=.212656f*c[0]+.715158f*c[1]+.072186f*c[2],hi=fmaxf(c[0],fmaxf(c[1],c[2])),s=hi-fminf(c[0],fminf(c[1],c[2]));for(int i=0;i<3;i++){float k=a[1+i]*a[0];c[i]=mix(l,c[i],1+k*(1-(k>0?1:k<0?-1:0)*s));}break;}
  case F_LGG:for(int i=0;i<3;i++)c[i]=sat(powf(sat(c[i]*(1.5f-.5f*a[i])+.5f*a[i]-.5f)*a[6+i],1/fmaxf(a[3+i],1e-4f)));break;
  case F_LEVELS:{float w=a[1]==a[0]?255/.00025f:255/(a[1]-a[0]);for(int i=0;i<3;i++)c[i]=c[i]*w-a[0]/255*w;break;}
  case F_TINT:for(int i=0;i<3;i++)c[i]=mix(c[i],c[i]*a[i]*2.55f,a[3]);break;
  case F_TONEMAP:{for(int i=0;i<3;i++)c[i]=powf(sat(c[i]-a[4]*a[5+i]*2.55f)*exp2f(a[1]),a[0]); float l=.2126f*c[0]+.7152f*c[1]+.0722f*c[2],L=sat(10*(l-.45f)); for(int i=0;i<3;i++){float A=a[3]*c[i],n=mix(2*c[i]*l,1-2*(1-l)*(1-c[i]),L);c[i]+=(1-A)*A*n;} float g=(c[0]+c[1]+c[2])/3;for(int i=0;i<3;i++){float d=(c[i]-g)*a[2];c[i]=(c[i]+d)/(1+d);}break;}
  case F_MONO:{int p=(int)a[0];const float*k=p>0&&p<18?MONO[p-1]:a+1;float g=k[0]*c[0]+k[1]*c[1]+k[2]*c[2];for(int i=0;i<3;i++)c[i]=sat(mix(g,c[i],a[4]));break;}
  case F_FILMIC:{ /* strength, fade, contrast, linearization, bleach, saturation, 3 curves, base curve, base gamma, effect gamma, 3 gammas, 3 weights */
    v3 b,m;float l=0; for(int i=0;i<3;i++){b[i]=mix(.01f,powf(sat(c[i]),a[3]),a[2]);l+=b[i]*a[15+i];} for(int i=0;i<3;i++)b[i]=powf(fabsf(b[i]),1/fmaxf(a[10],1e-3f));
    for(int i=0;i<3;i++){float k=fabsf(a[6+i])<1e-3f?1e-3f:a[6+i],e=1/(1+expf(k/2)),d=(1/(1+expf(-k*(l-.5f)))-e)/(1-2*e); d=powf(fabsf(d),1/fmaxf(a[11],1e-3f));d=mix(d,1-d,a[4]);d=powf(fabsf(d),1/fmaxf(a[12+i],1e-3f)); float x=b[i],q=(2*d-1)*(d<.5f?x-x*x:sqrtf(x<0?0:x)-x)+x; q=mix(x,q,a[0]); k=fabsf(a[9])<1e-3f?1e-3f:a[9];e=1/(1+expf(k/2)); m[i]=(1/(1+expf(-k*(q-.5f)))-e)/(1-2*e);}
    float s=a[5],f=a[1]; o[0]=m[0]*(1-s)+(m[1]+m[2])*s; o[1]=m[0]*s+m[1]*(1-f-s)+m[2]*(f+s); o[2]=m[0]*s+m[1]*(f+s)+m[2]*(1-f-s); float n=o[0]*a[15]+o[1]*a[16]+o[2]*a[17];
    for(int i=0;i<3;i++){float x=o[i],q=(2*n-1)*(n<.5f?x-x*x:sqrtf(x<0?0:x)-x)+x; c[i]=mix(b[i],powf(q<0?0:q,1/fmaxf(a[3],1e-3f)),a[0]);} break;}
  case F_LIGHT:{ /* MADHOUSE's own version of what these well-known sliders mean. 0..13: overall; 14..34: hue, light and colour of seven ranges */
    for(int i=0;i<3;i++){float t=i==0?.18f*a[12]:i==2?-.18f*a[12]:0,g=i==1?-.12f*a[13]:.06f*a[13];c[i]=sat(c[i]*(1+t)*(1+g));}
    float hi=fmaxf(c[0],fmaxf(c[1],c[2])),lo=fminf(c[0],fminf(c[1],c[2])),d=hi-lo,h=0,S=hi>1e-5f?d/hi:0,V=hi; if(d>1e-5f){h=hi==c[0]?(c[1]-c[2])/d:hi==c[1]?2+(c[2]-c[0])/d:4+(c[0]-c[1])/d;h/=6;if(h<0)h+=1;}
    static const float H[8]={0,1/12.f,1/6.f,1/3.f,.5f,2/3.f,5/6.f,1}; int k=0;while(k<6&&h>=H[k+1])k++; float w=(h-H[k])/(H[k+1]-H[k]); int n=(k+1)%7; float hs[2]; for(int i=0;i<2;i++){int q=i?n:k;float z=a[14+q],at=i?H[k+1]:H[k];int j=i?k+1:k; float up=j<7?H[j+1<8?j+1:7]-H[j]:1/12.f,dn=j>0?H[j]-H[j-1]:1/6.f; hs[i]=at+(z>0?z*up:z*dn);}
    h=mix(hs[0],hs[1],w);h-=floorf(h); float li=mix(a[21+k],a[21+n],w),co=mix(a[28+k],a[28+n],w); V*=exp2f(li*S); S=S*(1+co);
    V=(V-a[0]/255)/fmaxf((a[1]-a[0])/255,1e-3f); V=powf(sat(V*exp2f(a[2])),exp2f(-a[3])); {float e=0;for(int i=0;i<5;i++){float x=1-fabsf(V-.25f*i)*4;if(x>0)e+=x*a[4+i];} V=powf(V,exp2f(-e));} V=a[9]>=0?mix(V,V*V*(3-2*V),a[9]):mix(V,.5f+(V-.5f)*.5f,-a[9]);
    S=S*(1+a[10]);S=sat(S*(1+a[11]*(1-sat(S)))); float x=h*6;int q=(int)x;x-=q;float p0=V*(1-S),p1=V*(1-S*x),p2=V*(1-S*(1-x)); switch(q%6){case 0:c[0]=V;c[1]=p2;c[2]=p0;break;case 1:c[0]=p1;c[1]=V;c[2]=p0;break;case 2:c[0]=p0;c[1]=V;c[2]=p2;break;case 3:c[0]=p0;c[1]=p1;c[2]=V;break;case 4:c[0]=p2;c[1]=p0;c[2]=V;break;default:c[0]=V;c[1]=p0;c[2]=p1;} break;}
  case F_TABLE:{ if(!tb_)break; int n=tn_,i0[3];float w[3];for(int i=0;i<3;i++){float v=sat(c[i])*(n-1);i0[i]=(int)v;if(i0[i]>n-2)i0[i]=n-2;w[i]=v-i0[i];} float q[3]={0,0,0}; for(int j=0;j<8;j++){const uint8_t*e=tb_+(((size_t)(i0[2]+(j>>2))*n+i0[1]+((j>>1)&1))*n+i0[0]+(j&1))*3;float k=(j&1?w[0]:1-w[0])*(j&2?w[1]:1-w[1])*(j&4?w[2]:1-w[2]);for(int i=0;i<3;i++)q[i]+=e[i]*k/255;}
    float lc=sqrtf(c[0]*c[0]+c[1]*c[1]+c[2]*c[2]),lq=sqrtf(q[0]*q[0]+q[1]*q[1]+q[2]*q[2]),L=mix(lc,lq,a[1]);for(int i=0;i<3;i++)c[i]=sat(mix(lc>1e-5f?c[i]/lc:.57735f,lq>1e-5f?q[i]/lq:.57735f,a[0])*L);break;}
  case F_SELECT:selective(a,c);break;
  case F_MATRIX:for(int i=0;i<3;i++)o[i]=a[i*3]*c[0]+a[i*3+1]*c[1]+a[i*3+2]*c[2];for(int i=0;i<3;i++)c[i]=sat(mix(c[i],o[i],a[9]));break;
  }
  for(int i=0;i<3;i++)c[i]=sat(c[i]);
}
float fx_boost=1;    /* over 1: colours go further than the preset says. Done here, where they can be kept in range */
static void bake(const cfx*f,int n,uint16_t*l){for(int b=0;b<FX_N;b++)for(int g=0;g<FX_N;g++)for(int r=0;r<FX_N;r++,l+=4){v3 c={r/(float)(FX_N-1),g/(float)(FX_N-1),b/(float)(FX_N-1)};v3 b0={c[0],c[1],c[2]}; for(int i=0;i<n;i++)colour(f+i,c); if(fx_boost>1)for(int i=0;i<3;i++)c[i]=sat(b0[i]+(c[i]-b0[i])*fx_boost);for(int i=0;i<3;i++)l[i]=(uint16_t)(c[i]*65535+.5f);l[3]=0;}}
/* technique name, colour effect, file, {setting, count}..., defaults */
static const struct{const char*t,*sec;int k;struct{const char*n;int c;}s[16];float d[18];}CF[]={
 {"FilmicPass","FilmicPass.fx",F_FILMIC,{{"Strength",1},{"Fade",1},{"Contrast",1},{"Linearization",1},{"Bleach",1},{"Saturation",1},{"RedCurve",1},{"GreenCurve",1},{"BlueCurve",1},{"BaseCurve",1},{"BaseGamma",1},{"EffectGamma",1},{"EffectGammaR",1},{"EffectGammaG",1},{"EffectGammaB",1},{"LumCoeff",3}},{.85f,.4f,1,.5f,0,-.15f,1,1,1,1.5f,1,.65f,1,1,1,.212656f,.715158f,.072186f}},
 {"Curves","Curves.fx",F_CURVES,{{"Mode",1},{"Formula",1},{"Contrast",1}},{0,4,.65f}},
 {"DPX","DPX.fx",F_DPX,{{"RGB_Curve",3},{"RGB_C",3},{"Contrast",1},{"Saturation",1},{"Colorfulness",1},{"Strength",1}},{8,8,8,.36f,.36f,.34f,.1f,3,2.5f,.2f}},
 {"Technicolor","Technicolor.fx",F_TECHNI,{{"Power",1},{"RGBNegativeAmount",3},{"Strength",1}},{4,.88f,.88f,.88f,.4f}},
 {"Technicolor2","Technicolor2.fx",F_TECHNI2,{{"ColorStrength",3},{"Brightness",1},{"Saturation",1},{"Strength",1}},{.2f,.2f,.2f,1,1,1}},
 {"Vibrance","Vibrance.fx",F_VIBR,{{"Vibrance",1},{"VibranceRGBBalance",3}},{.15f,1,1,1}},
 {"LiftGammaGain","LiftGammaGain.fx",F_LGG,{{"RGB_Lift",3},{"RGB_Gamma",3},{"RGB_Gain",3}},{1,1,1,1,1,1,1,1,1}},
 {"Levels","Levels.fx",F_LEVELS,{{"BlackPoint",1},{"WhitePoint",1}},{16,235}},
 {"Tint","Sepia.fx",F_TINT,{{"Tint",3},{"Strength",1}},{.55f,.43f,.42f,.58f}},
 {"Tonemap","Tonemap.fx",F_TONEMAP,{{"Gamma",1},{"Exposure",1},{"Saturation",1},{"Bleach",1},{"Defog",1},{"FogColor",3}},{1,0,0,0,0,0,0,1}},
 {"Monochrome","Monochrome.fx",F_MONO,{{"Monochrome_preset",1},{"Monochrome_conversion_values",3},{"Monochrome_color_saturation",1}},{0,.21f,.72f,.07f,0}},
 {"ColorMatrix","ColorMatrix.fx",F_MATRIX,{{"ColorMatrix_Red",3},{"ColorMatrix_Green",3},{"ColorMatrix_Blue",3},{"Strength",1}},{.817f,.183f,0,.333f,.667f,0,0,.125f,.875f,1}},
};
/* ---- effects that need the pixels around a pixel: name, file, what it does, settings and their usual values ---- */
static const struct{const char*t,*sec;int op;const char*s[6];float d[7];}NX[]={
 {"LumaSharpen","LumaSharpen.fx",NB_LUMA,{"sharp_strength","sharp_clamp","pattern","offset_bias"},{.65f,.035f,1,1}},
 {"UnsharpMask","UnsharpMask.fx",NB_UNSHARP,{"Strength","BrightClamp","DarkClamp","BlurRadius","BlurOffset"},{.3f,.04f,.04f,1,1}},
 {"HighPassSharp","HighPassSharpen.fx",NB_UNSHARP,{"HighPassSharpStrength","HighPassLightIntensity","HighPassDarkIntensity","HighPassSharpRadius","HighPassSharpOffset"},{.4f,1,1,1,1}},
 {"AdaptiveSharpen","AdaptiveSharpen.fx",NB_CAS,{"curve_height"},{1,1}},
 {"ContrastAdaptiveSharpen","CAS.fx",NB_CAS,{"Sharpening","Contrast"},{1,0}}, {"CAS","CAS.fx",NB_CAS,{"Sharpening","Contrast"},{1,0}},
 {"FilmicAnamorphSharpen","FilmicAnamorphSharpen.fx",NB_CAS,{"Strength"},{60,1}}, {"FilmicSharpen","FilmicSharpen.fx",NB_CAS,{"Strength"},{100,1}},
 {"Mode1","FineSharp.fx",NB_CAS,{"sstr"},{2,1}}, {"Mode2","FineSharp.fx",NB_CAS,{"sstr"},{2,1}}, {"Mode3","FineSharp.fx",NB_CAS,{"sstr"},{2,1}},
 {"Smart_Sharp","Smart_Sharp.fx",NB_CAS,{"Sharpness"},{.625f,1}}, {"DELC_Sharpen","DELC_Sharpen.fx",NB_CAS,{"Sharpening"},{1,0}}, {"SharpenFSR","FSR.fx",NB_CAS,{"Sharpness"},{1,1}},
 {"CA","ChromaticAberration.fx",NB_CA,{"Shift","Strength"},{2.5f,-.5f,.5f}},
 {"FXAA","FXAA.fx",NB_FXAA,{"Subpix","EdgeThreshold","EdgeThresholdMin"},{.25f,.125f,0}},
 {"SMAA","SMAA.fx",NB_FXAA,{"-","EdgeDetectionThreshold"},{.1f,.1f,.02f}}, {"CMAA","CMAA.fx",NB_FXAA,{"-"},{.1f,.12f,.02f}}, {"CMAA2","CMAA2.fx",NB_FXAA,{"-"},{.1f,.12f,.02f}},
 {"SurfaceBlur","SurfaceBlur.fx",NB_SURF,{"BlurRadius","BlurOffset","BlurEdge","BlurStrength"},{1,1,.5f,1}},
 {"BUMPMAPPING","Bumpmapping.fx",NB_EMBOSS,{"RANGE","EMBOSS","CONTRAST"},{1,1,.2f}},
 {"Deband","Deband.fx",NB_DEBAND,{"range","t1"},{16,.007f}},
 {"HDR","FakeHDR.fx",NB_HDR,{"HDRPower","radius1","radius2"},{1.3f,.793f,.87f}}, {"FakeHDR","FakeHDR.fx",NB_HDR,{"HDRPower","radius1","radius2"},{1.3f,.793f,.87f}},
 {"SimpleBloom","SimpleBloom.fx",NB_SBLOOM,{"Blend","BlurMultiplier"},{0,.8f,1.23f}},
 {"GaussianBloom","GaussianBloom.fx",NB_GBLOOM,{"GaussianBloomStrength","GaussianBloomSaturation","GaussianBloomRadius","GaussianBloomOffset","Threshold","Exposure"},{.3f,.5f,2,2,.8f,3.5f}},
 {"MagicBloom","MagicBloom.fx",NB_GBLOOM,{"fBloom_Intensity"},{.4f,1,9,1,.55f,1.2f}}, {"BloomAndLensFlares","Bloom.fx",NB_GBLOOM,{"fBloomAmount","fBloomSaturation","-","-","fBloomThreshold"},{.8f,.8f,9,1,.8f,1}},
 {"NeoBloom","NeoBloom.fx",NB_GBLOOM,{"uIntensity","uSaturation"},{.5f,1,9,1,.6f,1.2f}}, {"Bloom","qUINT_bloom.fx",NB_GBLOOM,{"BLOOM_INTENSITY"},{1.2f,1.2f,9,1,.6f,.8f}}, {"prod80_02_Bloom","PD80_02_Bloom.fx",NB_GBLOOM,{"BloomMix","BloomSaturation","-","-","BloomLimit"},{.5f,1,9,1,.33f,.7f}},
 {"GaussianBlur","GaussianBlur.fx",NB_BLUR,{"GaussianBlurStrength","GaussianBlurRadius","GaussianBlurOffset"},{.3f,1,1}},
 {"Clarity","Clarity.fx",NB_CLARITY,{"ClarityStrength","ClarityDarkIntensity","ClarityLightIntensity","ClarityRadius","ClarityOffset"},{.4f,.4f,0,3,2}},
 {"TiltShift","TiltShift.fx",NB_TILT,{"Axis","Offset","BlurCurve","BlurMultiplier"},{0,.05f,1,6}},
};
static fx_cb*next(fx_plan*pl,int op,int src,int dst){ if(pl->np>=FX_PASSES)return 0; fx_cb*c=&pl->p[pl->np++]; memset(c,0,sizeof*c);c->op=op;c->src=src;c->dst=dst;c->mix=1;c->ls=1;return c; }
/* 1: added, 0: no room left */
static int around(fx_plan*pl,const char*ini,int k){
  float a[7]; memcpy(a,NX[k].d,sizeof a); int two=NX[k].op==NB_CA||NX[k].op==NB_SBLOOM; for(int j=0,o=0;j<6&&NX[k].s[j];j++){int n=two&&!j?2:1;vals(ini,NX[k].sec,NX[k].s[j],a+o,n);o+=n;} for(int j=0;j<7;j++)if(!(fabsf(a[j])<1e4f))a[j]=NX[k].d[j];
  int op=NX[k].op,low=op==NB_UNSHARP||op==NB_SBLOOM||op==NB_GBLOOM||op==NB_BLUR||op==NB_CLARITY||op==NB_TILT; int first=pl->np==1&&pl->p[0].dst==FB_IMG; if(pl->np+(low?3:1)>FX_PASSES)return 0;
  fx_cb*l=&pl->p[pl->np-1]; if(first||l->dst==FB_IMG)l->dst=l->src==FB_A?FB_B:FB_A; int cur=l->dst; float sg=0,q[8]={0}; int ls=4,h=LO_GH,v=LO_GV; static const float SG[5]={1,3,6,9,12};
#define RAD(x) SG[(int)(x)<0?0:(int)(x)>4?4:(int)(x)]
  switch(op){
  case NB_LUMA:memcpy(q,a,16);if(!(q[1]>0))q[1]=1e-3f;break;
  case NB_UNSHARP:q[0]=a[0];q[1]=fabsf(a[1]);q[2]=fabsf(a[2]);sg=RAD(a[3])*(.4f+.6f*a[4]);ls=2;break;
  case NB_CAS:{float x=a[0];const char*t=NX[k].t; if(!strncasecmp(t,"Filmic",6))x/=100; else if(!strncasecmp(t,"Mode",4))x/=4; else if(!strcasecmp(t,"AdaptiveSharpen"))x*=.75f; q[0]=x<0?0:x>1.5f?1.5f:x; q[1]=a[1];q[2]=!strcasecmp(t,"AdaptiveSharpen")||!strncasecmp(t,"Mode",4)?.012f:0;break;}
  case NB_CA:memcpy(q,a,12);break;
  case NB_FXAA:q[0]=a[0];q[1]=a[1]<.03f?.03f:a[1];q[2]=a[2]<.01f?.01f:a[2]>.1f?.1f:a[2];break;
  case NB_SURF:q[0]=a[0];q[1]=a[1];q[2]=fmaxf(a[2],1e-3f);q[3]=sat(a[3]);break;
  case NB_EMBOSS:memcpy(q,a,12);break; case NB_DEBAND:q[0]=fminf(fmaxf(a[0],1),64);q[1]=fminf(fmaxf(a[1],.001f),.05f);break; case NB_HDR:memcpy(q,a,12);break;
  case NB_SBLOOM:q[0]=sat(a[0]);q[1]=a[1];sg=a[2];h=LO_SBH;v=LO_SBV;break;
  case NB_GBLOOM:q[0]=sat(a[0]);q[1]=a[1];sg=RAD(a[2])*fmaxf(a[3],1)*2;if(a[2]>4)sg=a[2]*4;break;
  case NB_BLUR:q[0]=sat(a[0]);sg=RAD(a[1])*fmaxf(a[2],.05f);ls=2;break;
  case NB_CLARITY:q[0]=sat(a[0]);q[1]=1-sat(a[1]);q[2]=1-sat(a[2]);sg=RAD(a[3])*fmaxf(a[4],1)*2;break;
  case NB_TILT:{float r=a[0]*.0174532925f;q[0]=sinf(r);q[1]=cosf(r);q[2]=a[1];q[3]=fmaxf(a[2],.1f);sg=fmaxf(a[3],.1f)*3;break;}
  }
  if(low){ fx_cb*x=next(pl,h,cur,FB_C),*y=next(pl,v,FB_C,FB_D); x->ls=y->ls=ls; if(h==LO_SBH){x->q[0]=sg;y->q[0]=sg/ls;}
    else { x->q[0]=y->q[0]=sg/ls; if(op==NB_GBLOOM){ float t[3]={1,1,1}; x->q[1]=!strcasecmp(NX[k].t,"GaussianBloom")?1:2;x->q[2]=x->q[1]==1?fmaxf(a[4],.05f):sat(a[4]);x->q[3]=a[5]; vals(ini,NX[k].sec,"BloomTint",t,3);memcpy(x->q+4,t,12);} } }
  fx_cb*m=next(pl,op,cur,FB_IMG); m->ls=ls; memcpy(m->q,q,sizeof m->q); pl->big=1; return 1;
}
static fx_stage*stage(fx_plan*pl){ fx_cb*c=&pl->p[pl->np-1]; if(c->n>=FX_STAGES)return 0; return &c->s[c->n++]; }
int fx_parse(const char*ini,fx_plan*pl,uint16_t*lut){
  memset(pl,0,sizeof*pl); pl->cb.mix=1; next(pl,NB_NONE,FB_IMG,FB_IMG); const char*t=0; for(const char*l=ini;l&&*l&&*l!='[';l=strchr(l,'\n'),l=l?l+1:0) if(!strncasecmp(l,"Techniques=",11))t=l+11; if(!t)return 0; if(lut)table_read(ini); int hast=strstr(ini,"[madhouse.lut]")!=0;
  cfx run[12];int nr=0,nl=0,full=0;
#define FLUSH() do{ if(nr){ fx_stage*s_=nl<FX_LUTS?stage(pl):0; if(s_){ if(lut)bake(run,nr,lut+(size_t)nl*(FX_LUT_BYTES/2)); s_->type=ST_LUT;s_->lut=nl++; } else full=1; nr=0; } }while(0)
  while(*t&&*t!='\n'&&*t!='\r'){ char n[64],f[64]="";int k=0;while(*t&&*t!=','&&*t!='\n'&&*t!='\r'){if(k<63)n[k++]=*t;t++;}n[k]=0;if(*t==',')t++; char*at=strchr(n,'@');if(at){*at=0;snprintf(f,sizeof f,"%s",at+1);} if(!*n)continue;
    int done=0; for(size_t i=0;i<sizeof CF/sizeof*CF&&!done;i++) if(!strcasecmp(n,CF[i].t)&&(!*f||!strcasecmp(f,CF[i].sec))){ if(nr==12)FLUSH(); cfx*q=&run[nr++];q->k=CF[i].k;memset(q->a,0,sizeof q->a);memcpy(q->a,CF[i].d,sizeof CF[i].d);int o=0;for(int j=0;j<16&&CF[i].s[j].n;j++){vals(ini,CF[i].sec,CF[i].s[j].n,q->a+o,CF[i].s[j].c);o+=CF[i].s[j].c;} done=1;}
    if(!done&&!strcasecmp(n,"Lightroom")){ if(nr==12)FLUSH(); cfx*q=&run[nr++];q->k=F_LIGHT;memset(q->a,0,sizeof q->a);q->a[1]=255; static const char*W[]={"BLACK_LEVEL","WHITE_LEVEL","EXPOSURE","GAMMA","BLACKS_CURVE","SHADOWS_CURVE","MIDTONES_CURVE","HIGHLIGHTS_CURVE","WHITES_CURVE","CONTRAST","SATURATION","VIBRANCE","TEMPERATURE","TINT"},*C_[]={"RED","ORANGE","YELLOW","GREEN","AQUA","BLUE","MAGENTA"},*T_[]={"HUESHIFT","EXPOSURE","SATURATION"}; char key[80];const char*sc=*f?f:"qUINT_lightroom.fx";
      for(int i=0;i<14;i++){snprintf(key,sizeof key,"LIGHTROOM_GLOBAL_%s",W[i]);vals(ini,sc,key,q->a+i,1);} for(int j=0;j<3;j++)for(int i=0;i<7;i++){snprintf(key,sizeof key,"LIGHTROOM_%s_%s",C_[i],T_[j]);vals(ini,sc,key,q->a+14+7*j+i,1);} done=1; }
    if(!done&&!strcasecmp(n,"prod80_04_SelectiveColor_v2")){ if(nr==12)FLUSH(); cfx*q=&run[nr++];q->k=F_SELECT;memset(q->a,0,sizeof q->a);q->a[103]=1; static const char*G_[]={"r","o","y","yg","g","gc","c","cb","b","bm","m","mr","w","bk","n"},*W_[]={"cya","mag","yel","bla","sat","lig","lig_curve"}; char key[32]; for(int g=0;g<15;g++)for(int i=0;i<(g<12?7:5);i++){snprintf(key,sizeof key,"%s_adj_%s",G_[g],W_[i]);if(g*7+i<103)vals(ini,"PD80_04_Selective_Color_v2.fx",key,q->a+g*7+i,1);} vals(ini,"PD80_04_Selective_Color_v2.fx","corr_method",q->a+103,1); done=1; }
    if(!done&&hast&&(!strcasecmp(n,"LUT")||!strcasecmp(n,"MultiLUT")||!strcasecmp(n,"ApplyLUT"))){ if(nr==12)FLUSH(); cfx*q=&run[nr++];q->k=F_TABLE;memset(q->a,0,sizeof q->a);q->a[0]=q->a[1]=1; if(!strcasecmp(n,"ApplyLUT"))vals(ini,"LUTTools.fx","LutChromaLuma",q->a,2); else {const char*sc=!strcasecmp(n,"LUT")?"LUT.fx":"MultiLUT.fx";vals(ini,sc,"fLUT_AmountChroma",q->a,1);vals(ini,sc,"fLUT_AmountLuma",q->a+1,1);} done=1; }
    if(!done&&!strncasecmp(n,"lilium__",8)){pl->nskip++;continue;}      /* tools for a PC's HDR output. The console does that part itself */
    if(!done)for(size_t i=0;i<sizeof NX/sizeof*NX;i++)if(!strcasecmp(n,NX[i].t)&&(!*f||!strcasecmp(f,NX[i].sec))){ FLUSH(); done=1; if(!around(pl,ini,(int)i))full=1; break; }
    if(!done){ static const char*AA[]={"TAA","HQ4X","LaunchpadTAA",0}; int skip=0;for(int i=0;AA[i];i++)skip|=!strcasecmp(n,AA[i]); if(skip){pl->nskip++;continue;} }   /* only smooth edges, which other steps or the game do */
    int sg=!strcasecmp(n,"SimpleGrain"),ty=!strcasecmp(n,"FilmGrain")||sg?ST_GRAIN:!strcasecmp(n,"Vignette")?ST_VIGNETTE:!strcasecmp(n,"Border")||!strcasecmp(n,"Letterbox")?ST_BORDER:0;
    if(!done&&ty){ FLUSH(); fx_stage*s=stage(pl); if(s){ float*p=s->p;s->type=ty;done=1;
      if(ty==ST_GRAIN){p[0]=.5f;p[1]=.4f;p[2]=.5f;p[3]=6;vals(ini,"FilmGrain.fx","Intensity",p,1);vals(ini,"FilmGrain.fx","Variance",p+1,1);vals(ini,"FilmGrain.fx","Mean",p+2,1);vals(ini,"FilmGrain.fx","SignalToNoiseRatio",p+3,1); if(sg){p[0]=.4f;p[1]=.4f;p[2]=.5f;p[3]=6;vals(ini,"SimpleGrain.fx","Intensity",p,1);}}
      else if(ty==ST_VIGNETTE){p[1]=1;p[2]=2;p[3]=-1;p[4]=2;p[5]=p[6]=.5f;static const char*K[]={"Type","Ratio","Radius","Amount","Slope"};for(int i=0;i<5;i++)vals(ini,"Vignette.fx",K[i],p+i,1);vals(ini,"Vignette.fx","Center",p+5,2);if(fabsf(p[2])<1e-3f)p[2]=1e-3f;}
      else {p[2]=2.35f;vals(ini,"Border.fx","border_width",p,2);vals(ini,"Border.fx","border_ratio",p+2,1);vals(ini,"Border.fx","border_color",p+3,3);if(!strcasecmp(n,"Letterbox")){p[0]=p[1]=0;p[2]=2.4f;p[3]=p[4]=p[5]=0;vals(ini,"Letterbox.fx","DesiredAspect",p+2,1);vals(ini,"Letterbox.fx","Color",p+3,3);}if(p[2]<.1f)p[2]=.1f;} } else full=1; }
    if(done&&pl->nname<12)snprintf(pl->name[pl->nname++],24,"%.23s",n); else if(!done){size_t z=strlen(pl->miss);snprintf(pl->miss+z,sizeof pl->miss-z,"%s%.30s",pl->nmiss?", ":"",n);pl->nmiss++;} }
  FLUSH(); if(full)pl->nmiss++; for(int i=0;i<pl->np;i++)for(unsigned j=0;j<pl->p[i].n&&pl->cb.n<FX_STAGES;j++)pl->cb.s[pl->cb.n++]=pl->p[i].s[j]; return pl->nname;
}
