/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* Picture effects, frame rate and 120 Hz for any PS5 game that shows frames through Sony's graphics library.
 * The approach of running a compute pass on the finished frame, and the working register values, come from
 * ViceTuner (GPL-3.0, github.com/HSgod/ViceTuner). Differences: import slots are found per game instead of listed,
 * nothing is written to game code, and the pass goes into the game's own command list just before the flip. */
#include "engine.h"
#include "gfx.h"
#include "gfx_shader.h"
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
typedef int (*reg_t)(int,int,int,const uint64_t*,int,const void*,int,void*); typedef void (*attr_t)(void*,uint64_t,uint32_t,uint32_t,uint32_t,uint64_t,uint32_t,uint64_t);
typedef uint32_t*(*flip_t)(void*,uint32_t,int,uint32_t,int64_t); typedef int (*rate_t)(int,int); typedef int (*cpuflip_t)(int,int,int,int64_t); typedef int (*unreg_t)(int,int); typedef uint32_t*(*nop_t)(void*,uint32_t); typedef int (*out_t)(int,int,void*,int,int);
typedef struct { uint64_t va; uint64_t fmt; uint16_t w,h; uint8_t set,ok; } gbuf;
static struct {
  uint8_t *base; uint64_t orig[GOT_N]; nop_t nop; out_t can,conf;
  gbuf b[16]; struct{const void*at;uint64_t fmt;uint32_t w,h,dcc;}a[8]; int na;
  uint8_t *mem; int fx,bank; fx_cb cb[2]; uint32_t seq,frames,done,passes; double swapped;
  int fps,hz120,hz; int handle,game_rate,force,unreal; const char *why;
} X={.game_rate=-1,.handle=-1,.force=-1,.hz=60,.why="Waiting for the game's first frame"};
#define LABEL(i) (X.mem+0x2000+(i)*64)
#define DESC(i) (X.mem+0x4000+(i)*0x400)
#define LUTS(k) (X.mem+FX_LUT_AT+(size_t)(k)*0x120000)
_Static_assert(FX_LUTS*FX_LUT_BYTES<=0x120000&&sizeof(fx_cb)+FX_CB<=0x400&&sizeof fx_shader<=0x2000,"layout");

int fx_pm4(uint32_t*d,uint64_t sh,uint64_t desc,uint64_t label,uint32_t seq,uint32_t w,uint32_t h){
  uint32_t*p=d;
#define E(x) (*p++=(uint32_t)(x))
  /* everything drawn so far is finished and written out, and the command reader waits for that */
  E(0xC0064900);E(0x0620E514);E(0x23010000);E(label);E(label>>32);E(seq);E(0);E(0);
  E(0xC0053C00);E(0x13);E(label);E(label>>32);E(seq);E(0xFFFFFFFF);E(10);
  E(0xC0065800);E(0);E(0xFFFFFFFF);E(0xFFFFFF);E(0);E(0);E(10);E(0xC3A0);
  E(0xC0027602);E(0x20C);E(sh>>8);E(sh>>40);
  E(0xC0027602);E(0x212);E(FX_RSRC1);E(FX_RSRC2);
  E(0xC0017602);E(0x228);E(0);
  E(0xC0037602);E(0x207);E(8);E(8);E(1);
  E(0xC0047602);E(0x240);E(0);E(0);E(desc);E(desc>>32);
  E(0xC0031502);E((w+7)/8);E((h+7)/8);E(1);E(5);
  /* the picture is finished and in memory before the flip that follows */
  E(0xC0064900);E(0x0620E528);E(0x23010000);E(label+4);E((label+4)>>32);E(seq);E(0);E(0);
  E(0xC0053C00);E(0x13);E(label+4);E((label+4)>>32);E(seq);E(0xFFFFFFFF);E(10);
#undef E
  return (int)(p-d);
}
static void inject(void*dcb,int idx){
  if(idx<0||idx>15)return; if(!X.b[idx].va){if(!X.passes)X.why="The game's screen was already set up when I started. Close the game and start it again";return;} gbuf*g=&X.b[idx]; if(!g->ok)return;
  uint32_t pm[FX_PM4_DW]; uint32_t seq=X.seq+1; int s=seq&7,k=__atomic_load_n(&X.bank,__ATOMIC_ACQUIRE); uint8_t*d=DESC(s); uint32_t t[8]={0};
  static int late; if(X.passes>=8&&*(volatile uint32_t*)(LABEL(s)+4)!=seq-8){if(++late>600){late=0;X.passes=0;}X.why="The console's graphics chip is behind, skipping a frame";return;} late=0;   /* that slot is still in use */
  int hdr10=(g->fmt>>56)==0x81; uint64_t v=g->va>>8; t[0]=(uint32_t)v; t[1]=(uint32_t)(v>>32)|(hdr10?50u:56u)<<20|((g->w-1u)&3u)<<30; t[2]=(g->w-1u)>>2|(g->h-1u)<<14; t[3]=0x91B00FAC; t[5]=0x00700000;
  fx_cb c=X.cb[k]; c.w=g->w;c.h=g->h;c.iw=1.f/g->w;c.ih=1.f/g->h;c.time=(float)(X.frames%3600)*16.667f; uint64_t l=(uint64_t)LUTS(k);c.lut_lo=(uint32_t)l;c.lut_hi=(uint32_t)(l>>32);
  c.flags=((uint16_t)(g->fmt>>32)==0x0704?FXF_HDR:0)|((uint32_t)g->fmt==0?FXF_BGR:0);
  int n=fx_pm4(pm,(uint64_t)X.mem,(uint64_t)d,(uint64_t)LABEL(s),seq,g->w,g->h);
  /* ask the game's own library for the room, then check it gave exactly that */
  uint32_t*p=X.nop(dcb,(uint32_t)n+2); if(!p){X.why="The game's command list had no room";return;}
  uint32_t*end=*(uint32_t**)((uint8_t*)dcb+0x10); long room=end-p; if(room<n||room>n+16){X.why="This game builds its frames in a way I don't know";X.fx=-1;return;}
  memcpy(d,t,32); memcpy(d+FX_CB,&c,sizeof c); __asm__ volatile("sfence":::"memory");
  memcpy(p,pm,(size_t)n*4); for(long i=n;i<room;i++)p[i]=0x80000000u; X.seq=seq; X.passes++; X.why=c.flags&FXF_HDR?"Running (HDR, colours are close but not exact)":"Running";
}
static void apply_rate(void){
  if(X.handle<0||!X.orig[GOT_RATE])return; int r=X.force,own=X.game_rate<0?-1:X.hz==120?(X.game_rate+1)*2-1:X.game_rate;
  if(X.fps>0){r=(X.hz+X.fps-1)/X.fps-1;if(r<0)r=0;} else if(X.fps<0)r=0; else {r=own;if(r<0)return;}
  if(X.unreal&&X.fps&&!eng_lifted&&(own<0||r<own)){if(own<0)return;r=own;}   /* Unreal still paces itself for its own cap: showing frames faster than that only makes them uneven */
  if(r!=X.force){X.force=r;((rate_t)X.orig[GOT_RATE])(X.handle,r);}
}
static void seen(int h,int idx){ if(h>=0&&X.handle<0)X.handle=h; if(idx>=0)X.frames++; }
static uint32_t*on_flip(void*dcb,uint32_t h,int idx,uint32_t mode,int64_t arg){ seen((int)h,idx); if(X.fx>0&&idx>=0)inject(dcb,idx); return ((flip_t)X.orig[GOT_FLIP])(dcb,h,idx,mode,arg); }
static int on_cpuflip(int h,int idx,int mode,int64_t arg){ seen(h,idx); if(X.fx>0&&!X.passes)X.why="This game shows its frames in a way effects can't join yet"; return ((cpuflip_t)X.orig[GOT_CPUFLIP])(h,idx,mode,arg); }
static int on_rate(int h,int r){ X.handle=h; X.game_rate=r; X.force=-1; if(X.fps||X.hz==120){apply_rate();return 0;} return ((rate_t)X.orig[GOT_RATE])(h,r); }
static void on_attr(void*at,uint64_t fmt,uint32_t tile,uint32_t w,uint32_t h,uint64_t opt,uint32_t dcc,uint64_t clr){
  int i=0;for(;i<X.na;i++)if(X.a[i].at==at)break; if(i==X.na){if(X.na<8)X.na++;else i=0;} X.a[i].at=at;X.a[i].fmt=fmt;X.a[i].w=w;X.a[i].h=h;X.a[i].dcc=dcc; ((attr_t)X.orig[GOT_ATTR])(at,fmt,tile,w,h,opt,dcc,clr);
}
static int on_unreg(int h,int set){ for(int i=0;i<16;i++)if(X.b[i].set==set)X.b[i].va=0; return ((unreg_t)X.orig[GOT_UNREG])(h,set); }
static int on_reg(int h,int set,int start,const uint64_t*b,int n,const void*at,int cat,void*opt){
  X.handle=h; if(X.hz120&&X.hz==60&&X.can&&X.conf){ uint64_t o[8]={0}; if(X.can(h,15,o,0,0)>0&&X.conf(h,15,o,0,0)>=0){X.hz=120;eng_log("120 Hz is on");} else {X.hz120=0;eng_log("120 Hz isn't available on this screen");} }
  int r=((reg_t)X.orig[GOT_REG])(h,set,start,b,n,at,cat,opt); if(r<0||!b||start<0||n<0||start+n>16)return r;
  uint64_t fmt=0;uint32_t w=0,hh=0,dcc=0; for(int i=0;i<X.na;i++)if(X.a[i].at==at){fmt=X.a[i].fmt;w=X.a[i].w;hh=X.a[i].h;dcc=X.a[i].dcc;}
  for(int i=0;i<n;i++){ gbuf g={b[i*4],fmt,(uint16_t)w,(uint16_t)hh,(uint8_t)set,0}; uint8_t f=fmt>>56; const char*no=0;
    if(!w)no="The screen buffers were set up before I could look"; else if(f!=0x80&&f!=0x81)no="This game's picture format isn't supported"; else if(w<640||w>3840||hh<360||hh>2160)no="This game's picture size isn't supported"; else if(b[i*4+1]||dcc)no="This game's picture is compressed, which effects can't handle yet"; else if(g.va&255||!g.va)no="Unexpected picture address";
    if(no)X.why=no; else g.ok=1; X.b[start+i]=g; }
  eng_log("screen: %ux%u, format %llx, %d buffers, %s",w,hh,(unsigned long long)fmt,n,X.b[start].ok?"effects can run":X.why); apply_rate(); return r;
}
/* ---- settings: read again whenever the file changes, so changes show while you play ---- */
static char*whole(const char*rel){return plat_get(rel,0);}
static void settings(void){
  char*t=whole("files/display.txt"),*l=t,*sv; int fps=0,hz=0,fx=0,st=100; if(t)for(l=strtok_r(t,"\r\n",&sv);l;l=strtok_r(0,"\r\n",&sv)){sscanf(l,"fps %d",&fps);sscanf(l,"hz120 %d",&hz);sscanf(l,"fx %d",&fx);sscanf(l,"strength %d",&st);} free(t);
  if(fps<-1||fps>240)fps=0; X.hz120=hz; X.fps=fps; if(X.handle>=0){X.force=X.fps||X.hz==120?-1:X.force;if(!X.fps&&X.game_rate>=0)X.force=-1;}
  if(!fx||X.fx<0){if(X.fx>0){X.fx=0;X.why="Off";}else if(!X.fx)X.why="Off";return;}
  char*p=whole("files/preset.ini"); if(!p){X.fx=0;X.why="No preset chosen";return;}
  if(!X.nop||!X.orig[GOT_FLIP]||!X.orig[GOT_REG]||!X.orig[GOT_ATTR]){X.why="This game shows its frames in a way effects can't join yet";free(p);return;}
  if(!X.mem){X.mem=plat_gpumem(4<<20,2<<20);if(!X.mem){X.why="The game left no graphics memory free";free(p);return;}memset(X.mem,0,0x10000);memcpy(X.mem,fx_shader,sizeof fx_shader);}
  while(plat_now()-X.swapped<0.5)usleep(50000);
  int k=!X.bank; static fx_plan pl; int n=fx_parse(p,&pl,(uint16_t*)LUTS(k)); free(p); if(!n||!pl.cb.n){X.fx=0;X.why="None of this preset's effects are supported yet";return;}
  pl.cb.mix=(st<0?0:st>100?100:st)/100.f; X.cb[k]=pl.cb; __asm__ volatile("sfence":::"memory"); __atomic_store_n(&X.bank,k,__ATOMIC_RELEASE); X.swapped=plat_now(); if(X.fx!=1){X.fx=1;if(!strcmp(X.why,"Off")||!strncmp(X.why,"No ",3))X.why="Starting";}
  eng_log("effects: %d ready%s%s",n,pl.nmiss?", not supported: ":"",pl.miss);
}
static void*watcher(void*x){
  (void)x;long m1=-2,m2=-2;uint32_t last=X.frames;double t=plat_now(); for(;;){ usleep(500000); long a=plat_mtime("files/display.txt"),b=plat_mtime("files/preset.ini"); if(a!=m1||b!=m2){m1=a;m2=b;settings();apply_rate();} { static int was; if(was!=eng_lifted){was=eng_lifted;apply_rate();} }
    double n=plat_now(); if(n-t>=2){uint32_t f=X.frames; char s[400];int k=snprintf(s,sizeof s,"%.1f\n%s\n%d\n%u\n",(f-last)/(n-t),X.why,X.hz,X.passes); plat_put("files/stats.txt",s,k<(int)sizeof s?k:(int)sizeof s-1); last=f;t=n;} } return 0;
}
void gfx_start(uint8_t*base,const ue_profile*p){
  static void*const mine[GOT_N]={(void*)on_flip,(void*)on_reg,(void*)on_attr,(void*)on_rate,(void*)on_cpuflip,(void*)on_unreg};
  X.base=base; X.unreal=p->unreal; X.nop=(nop_t)plat_sym("libSceAgc.sprx","sceAgcCbNop"); X.can=(out_t)plat_sym("libSceVideoOut.sprx","sceVideoOutIsOutputSupported"); X.conf=(out_t)plat_sym("libSceVideoOut.sprx","sceVideoOutConfigureOutput");
  int n=0; settings(); for(int i=GOT_N-1;i>=0;i--){ if(!p->got[i])continue; void**at=(void**)(base+p->got[i]); void*f=plat_sym(i==GOT_FLIP?"libSceAgc.sprx":"libSceVideoOut.sprx",got_name[i]); if(!f)continue;
    if(*at!=f&&*at&&!((uint8_t*)*at>=base&&(uint8_t*)*at<base+p->text)){f=*at;eng_log("%s was already taken by another tool; working on top of it",got_name[i]);}
    X.orig[i]=(uint64_t)f; if(plat_poke(at,(uint64_t)mine[i])||*at!=mine[i]){X.orig[i]=0;eng_log("couldn't listen to %s",got_name[i]);}else n++; }
  if(!n){X.why="This game can't be adjusted";eng_log("picture and frame rate: nothing to hook in this game");} settings();
  pthread_t t;pthread_attr_t a;pthread_attr_init(&a);pthread_attr_setstacksize(&a,1<<19);pthread_attr_setdetachstate(&a,PTHREAD_CREATE_DETACHED);pthread_create(&t,&a,watcher,0); eng_log("picture and frame rate: listening to %d system calls",n);
}
