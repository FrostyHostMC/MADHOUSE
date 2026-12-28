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
enum{F_CURVES,F_DPX,F_TECHNI,F_TECHNI2,F_VIBR,F_LGG,F_LEVELS,F_TINT,F_TONEMAP,F_MONO,F_MATRIX};
typedef struct{int k;float a[14];}cfx;
static float curve1(float x,int f){
  switch(f){case 0:x=sinf(1.57079635f*x);return x*x;case 1:x-=.5f;return x/(.5f+fabsf(x))+.5f;case 2:return x*x*(3-2*x);case 3:{float e=expf(6*x);return(1.0524f*e-1.05248f)/(e+20.0855f);}
  case 4:return x*(x*(1.5f-x)+.5f);case 5:return x*x*x*(x*(x*6-15)+10);case 6:x-=.5f;return x/(fabsf(x)*1.25f+.375f)+.5f;case 7:return(x*(x*(x*(x*(x*(x*(1.6f*x-7.2f)+10.8f)-4.2f)-3.6f)+2.7f)-1.8f)+2.7f)*x*x;
  case 8:return -.5f*(x*2-1)*(fabsf(x*2-1)-2)+.5f;case 9:{float s=x<=.5f?1:0,h=s-.5f,q=x+h,r=-q*q+q;return fabsf(s-sqrtf(r<0?0:r))-h;}default:return x<.5f?x*x*2:(-2*x+4)*x-1;}
}
static const float MONO[17][3]={{.21f,.72f,.07f},{.3333333f,.3333334f,.3333333f},{.18f,.41f,.41f},{.25f,.39f,.36f},{.21f,.40f,.39f},{.20f,.41f,.39f},{.21f,.42f,.37f},{.22f,.42f,.36f},{.31f,.36f,.33f},{.28f,.41f,.31f},{.23f,.37f,.40f},{.33f,.36f,.31f},{.36f,.31f,.33f},{.21f,.42f,.37f},{.24f,.37f,.39f},{.27f,.36f,.37f},{.25f,.35f,.40f}};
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
  case F_MATRIX:for(int i=0;i<3;i++)o[i]=a[i*3]*c[0]+a[i*3+1]*c[1]+a[i*3+2]*c[2];for(int i=0;i<3;i++)c[i]=sat(mix(c[i],o[i],a[9]));break;
  }
  for(int i=0;i<3;i++)c[i]=sat(c[i]);
}
static void bake(const cfx*f,int n,uint16_t*l){for(int b=0;b<FX_N;b++)for(int g=0;g<FX_N;g++)for(int r=0;r<FX_N;r++,l+=4){v3 c={r/(float)(FX_N-1),g/(float)(FX_N-1),b/(float)(FX_N-1)};for(int i=0;i<n;i++)colour(f+i,c);for(int i=0;i<3;i++)l[i]=(uint16_t)(c[i]*65535+.5f);l[3]=0;}}
/* technique name, colour effect, file, {setting, count}..., defaults */
static const struct{const char*t,*sec;int k;struct{const char*n;int c;}s[6];float d[14];}CF[]={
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
int fx_parse(const char*ini,fx_plan*pl,uint16_t*lut){
  memset(pl,0,sizeof*pl); pl->cb.mix=1; const char*t=0; for(const char*l=ini;l&&*l&&*l!='[';l=strchr(l,'\n'),l=l?l+1:0) if(!strncasecmp(l,"Techniques=",11))t=l+11; if(!t)return 0;
  cfx run[12];int nr=0,nl=0,full=0; fx_cb*c=&pl->cb;
#define FLUSH() do{ if(nr){ if(c->n<FX_STAGES&&nl<FX_LUTS){ if(lut)bake(run,nr,lut+(size_t)nl*(FX_LUT_BYTES/2)); c->s[c->n].type=ST_LUT;c->s[c->n++].lut=nl++; } else full=1; nr=0; } }while(0)
  while(*t&&*t!='\n'&&*t!='\r'){ char n[64],f[64]="";int k=0;while(*t&&*t!=','&&*t!='\n'&&*t!='\r'){if(k<63)n[k++]=*t;t++;}n[k]=0;if(*t==',')t++; char*at=strchr(n,'@');if(at){*at=0;snprintf(f,sizeof f,"%s",at+1);} if(!*n)continue;
    int done=0; for(size_t i=0;i<sizeof CF/sizeof*CF&&!done;i++) if(!strcasecmp(n,CF[i].t)&&(!*f||!strcasecmp(f,CF[i].sec))){ if(nr==12)FLUSH(); cfx*q=&run[nr++];q->k=CF[i].k;memcpy(q->a,CF[i].d,sizeof q->a);int o=0;for(int j=0;j<6&&CF[i].s[j].n;j++){vals(ini,CF[i].sec,CF[i].s[j].n,q->a+o,CF[i].s[j].c);o+=CF[i].s[j].c;} done=1;}
    int ty=!strcasecmp(n,"FilmGrain")?ST_GRAIN:!strcasecmp(n,"Vignette")?ST_VIGNETTE:!strcasecmp(n,"Border")?ST_BORDER:0;
    if(!done&&ty){ FLUSH(); if(c->n<FX_STAGES){ fx_stage*s=&c->s[c->n++];float*p=s->p;s->type=ty;done=1;
      if(ty==ST_GRAIN){p[0]=.5f;p[1]=.4f;p[2]=.5f;p[3]=6;vals(ini,"FilmGrain.fx","Intensity",p,1);vals(ini,"FilmGrain.fx","Variance",p+1,1);vals(ini,"FilmGrain.fx","Mean",p+2,1);vals(ini,"FilmGrain.fx","SignalToNoiseRatio",p+3,1);}
      else if(ty==ST_VIGNETTE){p[1]=1;p[2]=2;p[3]=-1;p[4]=2;p[5]=p[6]=.5f;static const char*K[]={"Type","Ratio","Radius","Amount","Slope"};for(int i=0;i<5;i++)vals(ini,"Vignette.fx",K[i],p+i,1);vals(ini,"Vignette.fx","Center",p+5,2);if(fabsf(p[2])<1e-3f)p[2]=1e-3f;}
      else {p[2]=2.35f;vals(ini,"Border.fx","border_width",p,2);vals(ini,"Border.fx","border_ratio",p+2,1);vals(ini,"Border.fx","border_color",p+3,3);if(p[2]<.1f)p[2]=.1f;} } else full=1; }
    if(done&&pl->nname<12)snprintf(pl->name[pl->nname++],24,"%.23s",n); else if(!done){size_t z=strlen(pl->miss);snprintf(pl->miss+z,sizeof pl->miss-z,"%s%.30s",pl->nmiss?", ":"",n);pl->nmiss++;} }
  FLUSH(); if(full)pl->nmiss++; return pl->nname;
}
