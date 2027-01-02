/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* The PS5 side: an ELF that nexHEN starts inside the game when MADHOUSE asks (start.h). Stays on the thread it was given; the engine lives on another. */
#include "engine.h"
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <pthread.h>
#include <errno.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/sysctl.h>
#include <sys/time.h>
#include <sys/mman.h>
#include <ps5/kernel.h>
#include <ps5/klog.h>
#include <ps5/mdbg.h>
#include <ps5/payload.h>
#include "gfx.h"
int sceKernelSendNotificationRequest(int,void*,size_t,int);
/* The SDK reaches system memory through one shared channel with no lock: two threads in it at once can write to the wrong
 * place and take the console down. Every use in this file holds KL, and main() never returns, because the SDK's own exit
 * path uses the channel too. */
static pthread_mutex_t KL=PTHREAD_MUTEX_INITIALIZER;
#define K_IN pthread_mutex_lock(&KL)
#define K_OUT pthread_mutex_unlock(&KL)
double plat_now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec/1e9;}
void plat_notify(const char*m){if(!box_pop(m))return;struct{char pad[45];char msg[3075];}r;memset(&r,0,sizeof r);strncpy(r.msg,m,sizeof r.msg-1);sceKernelSendNotificationRequest(0,&r,sizeof r,0);}
/* The channel's pipe points at system memory after use, and the console frees what a closing pipe points at. Hold one extra
 * reference so closing the game never tears it down. nexHEN does this too since December 2026; then there is nothing to do. */
static void keep_pipe(void){
  payload_args_t*a=payload_get_args(); if(!a||!a->rwpipe)return; K_IN; pid_t me=getpid(); unsigned long fdp=kernel_get_proc_filedesc(me),tab=0,file=0; unsigned short type=0; unsigned flag=0,count=0;
  if(fdp&&!kernel_copyout(fdp,&tab,8)&&tab&&!kernel_copyout(tab+8+0x30*a->rwpipe[0],&file,8)&&file&&!kernel_copyout(file+0x20,&type,2)&&!kernel_copyout(file+0x24,&flag,4)&&!kernel_copyout(file+0x28,&count,4)&&type==3&&flag==3&&count==1){count=2;kernel_copyin(&count,file+0x28,4);}
  K_OUT; eng_log("channel: type %u, flags %x, count %u",type,flag,count);
}
/* Controller: the game has already opened it, so ask for its handle and read the current state */
static int(*pad_handle)(int,int,int),(*pad_state)(int,void*),(*pad_user)(int*);
static void pad_find(void){pad_handle=(void*)plat_sym("libScePad.sprx","scePadGetHandle");pad_state=(void*)plat_sym("libScePad.sprx","scePadReadState");pad_user=(void*)plat_sym("libSceUserService.sprx","sceUserServiceGetInitialUser");if(!pad_handle||!pad_state||!pad_user)eng_log("the controller can't be read in this game");}
extern volatile int menu_open; int menu_mine(void);
int plat_pad(eng_pad*o){
  if(menu_open&&!menu_mine()){memset(o,0,sizeof*o);return 0;}
  static int h=-1;static double next; int(*handle)(int,int,int)=pad_handle,(*state)(int,void*)=pad_state,(*user)(int*)=pad_user;
  if(!handle||!state||!user)return -1; if(h<0){int u;if(plat_now()<next)return -1;next=plat_now()+1;if(user(&u)||(h=handle(u,0,0))<0)return -1;}
  union{uint8_t b[512];uint32_t w;}d;memset(&d,0,sizeof d);if(state(h,&d)){h=-1;return -1;} if(!d.b[76]||d.w>>31){o->buttons=0;o->touch=0;return 0;}
  static const struct{uint32_t p,o;}M[]={{0x10,B_UP},{0x40,B_DOWN},{0x80,B_LEFT},{0x20,B_RIGHT},{0x4000,B_CROSS},{0x2000,B_CIRCLE},{0x8000,B_SQUARE},{0x1000,B_TRIANGLE},{0x400,B_L1},{0x800,B_R1},{0x100,B_L2},{0x200,B_R2},{2,B_L3},{4,B_R3},{8,B_OPTIONS},{0x100000,B_PAD}};
  o->buttons=0;for(size_t i=0;i<sizeof M/sizeof*M;i++)if(d.w&M[i].p)o->buttons|=M[i].o; o->touch=d.b[52]>0; o->tx=d.b[60]|d.b[61]<<8;o->ty=d.b[62]|d.b[63]<<8; return 0;
}
void*plat_sym(const char*lib,const char*name){uint32_t h;void*r=0;K_IN;pid_t p=getpid();if(!kernel_dynlib_handle(p,lib,&h))r=(void*)kernel_dynlib_dlsym(p,h,name);K_OUT;return r;}
int plat_poke(void*at,uint64_t v){K_IN;pid_t p=getpid();intptr_t pg=(intptr_t)at&~0x3FFFll;if(!kernel_mprotect(p,pg,0x4000,3))*(volatile uint64_t*)at=v;else mdbg_copyin(p,&v,(intptr_t)at,8);K_OUT;return*(volatile uint64_t*)at==v?0:-1;}
/* Unity's C# module: MADHOUSE wrote down what this game calls it */
void*plat_il(const char*name){ static char lib[80]; if(!*lib){char*u=plat_get("unity",0);snprintf(lib,sizeof lib,"%s",u?u:"");lib[strcspn(lib,"\r\n")]=0;free(u);if(!*lib)strcpy(lib,"Il2CppUserAssemblies.prx");}
  static const char*const T[]={"Il2CppUserAssemblies.prx","Il2cppUserAssemblies.prx","il2cppuserassemblies.prx","GameAssembly.prx"}; void*r=plat_sym(lib,name); if(!r)for(size_t i=0;i<sizeof T/sizeof*T&&!r;i++){r=plat_sym(T[i],name);if(r)strcpy(lib,T[i]);} if(!r){K_IN;pid_t p=getpid();r=(void*)kernel_dynlib_dlsym(p,0,name);K_OUT;} return r; }
/* Program code can't be read or written the ordinary way, so go through the system's debugging channel, and check what arrived */
int plat_code_read(const void*at,void*to,size_t n){K_IN;int r=mdbg_copyout(getpid(),(intptr_t)at,to,n);K_OUT;return r?-1:0;}
int plat_code_write(void*at,const void*from,size_t n){char b[256];if(n>sizeof b)return -1;K_IN;int r=mdbg_copyin(getpid(),from,(intptr_t)at,n);if(!r)r=mdbg_copyout(getpid(),(intptr_t)at,b,n);K_OUT;return r||memcmp(b,from,n)?-1:0;}
void*plat_gpumem(size_t n,size_t al){
  K_IN; pid_t p=getpid();uint32_t h=1;if(!kernel_dynlib_dlsym(p,h,"sceKernelMapDirectMemory"))h=0x2001; uint64_t(*size)(void)=(void*)kernel_dynlib_dlsym(p,h,"sceKernelGetDirectMemorySize");int(*get)(int64_t,int64_t,uint64_t,uint64_t,int,int64_t*)=(void*)kernel_dynlib_dlsym(p,h,"sceKernelAllocateDirectMemory");int(*map)(void**,uint64_t,int,int,int64_t,uint64_t)=(void*)kernel_dynlib_dlsym(p,h,"sceKernelMapDirectMemory"); K_OUT;
  int64_t off=0;void*va=0;if(!size||!get||!map||get(0,(int64_t)size(),n,al,3,&off)||map(&va,n,0x33,0,off,al))return 0;return va;}
static uint8_t*base_;
/* Windows plugins (pe/): memory that can run, addresses nobody uses, and the gs register */
void*plat_exec(void*w,size_t n){void*p=mmap(w,n,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON|(w?MAP_FIXED:0),-1,0);if(p==MAP_FAILED)return 0;K_IN;int r=kernel_mprotect(getpid(),(intptr_t)p,n,7);K_OUT;if(!r)return p;munmap(p,n);return 0;}
static void*krn(const char*n){K_IN;pid_t p=getpid();void*r=(void*)kernel_dynlib_dlsym(p,1,n);if(!r)r=(void*)kernel_dynlib_dlsym(p,0x2001,n);K_OUT;return r;}
void*plat_reserve(void*w,size_t n){int(*f)(void**,size_t,int,size_t)=krn("sceKernelReserveVirtualRange");void*p=w;if(f&&!f(&p,n,0,0x10000)&&p)return p;p=mmap(w,n,PROT_NONE,MAP_PRIVATE|MAP_ANON,-1,0);return p==MAP_FAILED?0:p;}
int plat_gs(void*t){static int(*f)(int,void*);if(!f)f=krn("sysarch");if(!f)return -1;uint64_t v=(uint64_t)t,g=0;if(!t)return f(130,&g);return f(131,&v)||f(130,&g)||g!=v?-1:0;}
int pe_start(uint8_t*game,size_t n,const char*dir);
static void*plugins(void*x){(void)x;sleep(3);int r=pe_start(base_,0x30000000,"PC");eng_log("[pc] %s (%d)",r?"no Windows plugin runs":"Windows plugins are running",r);return 0;}
static int readable(const void*p,size_t n){static int f[2]={-1,-1};if(f[0]<0&&pipe(f))return 0;char j[64];if(n>64)n=64;ssize_t w=write(f[1],p,n);if(w<=0)return 0;read(f[0],j,w);return 1;}
static void tell(const char*m){ld_step(101,m);box_say(m);plat_notify(m);}
int eng_boot_unity(void),eng_boot_gta(void); static int is_x4;
static void*unity(void*x){(void)x;char m[220];int r=is_x4?eng_boot_gta():eng_boot_unity();if(r){snprintf(m,sizeof m,"Script mods didn't start: %s (step %d).",*eng_why?eng_why:"no reason given",-r);tell(m);}return 0;}
static void*engine(void*x){
  (void)x; char m[220]; int e=box_open(30);
  if(e==1)return 0;                                       /* MADHOUSE doesn't want us in this game */
  if(e){klog_printf("[madhouse] no link (%d)\n",-e);snprintf(m,sizeof m,"MADHOUSE is in the game, but couldn't reach the app (code %d). Nothing was changed.",-e);plat_notify(m);return 0;}
  box_run(); ld_step(8,"MADHOUSE is in the game");
  int menus=0; if(plat_mtime("pc")>=0){menus=1;eng_openlog();eng_log("MADHOUSE's part is in the game");keep_pipe();pad_find();pthread_t pt;pthread_attr_t pa;pthread_attr_init(&pa);pthread_attr_setstacksize(&pa,1<<20);pthread_attr_setdetachstate(&pa,PTHREAD_CREATE_DETACHED);pthread_create(&pt,&pa,plugins,0);if(plat_mtime("scripts-on")<0&&plat_mtime("files/display.txt")<0){if(plat_mtime("profile.txt")<0){eng_log("no notes about this game, so mod menus can't be drawn");return 0;} menus=2;}}   /* plugins draw their menus through the picture part */
  /* Only go on when the notes match the game in memory. It may still be settling, so look for a while.
   * A different version agrees nowhere; one pointer the game changed itself is no reason to stop. */
  is_x4=plat_mtime("gta4")>=0; int uni=(is_x4||plat_mtime("unity")>=0)&&plat_mtime("scripts-on")>=0; if(uni){eng_openlog();eng_log("MADHOUSE's part is in the game");keep_pipe();pad_find();pthread_t ut;pthread_attr_t ua;pthread_attr_init(&ua);pthread_attr_setstacksize(&ua,1<<20);pthread_attr_setdetachstate(&ua,PTHREAD_CREATE_DETACHED);pthread_create(&ut,&ua,unity,0);if((!menus&&plat_mtime("files/display.txt")<0)||plat_mtime("profile.txt")<0)return 0;}
  static ue_profile p; char*t=plat_get("profile.txt",0); if(!t||ue_profile_parse(t,&p)){free(t);tell("MADHOUSE couldn't read this game's program yet. Close the game and start it again. If this comes back, press Save a report on the game's page.");return 0;} free(t);
  int same=0; for(int go=0;go<60;go++){ if(go)usleep(500000); same=0; for(int i=0;i<p.nck;i++)same+=readable(base_+p.ck_at[i],8)&&*(uint8_t**)(base_+p.ck_at[i])==base_+p.ck_to[i]; if(same*4>=p.nck*3)break; }
  if(!p.nck||same*4<p.nck*3){if(menus==2){eng_log("this game doesn't match the notes (%d of %d), so mod menus can't be drawn",same,p.nck);return 0;}snprintf(m,sizeof m,"This game doesn't match MADHOUSE's notes (%d of %d). In MADHOUSE, press Read again on the game's page.",same,p.nck);tell(m);return 0;}
  if(!uni)eng_openlog(); eng_log("MADHOUSE's part is in the game (%d of %d points match)",same,p.nck); if(!uni){keep_pipe(); pad_find();} if(menus||plat_mtime("files/display.txt")>=0){eng_log("picture and frame rate: starting");gfx_start(base_,&p);eng_log("picture and frame rate: listening");}
  if(uni||plat_mtime("scripts-on")<0){ld_step(100,"");return 0;} ld_step(20,"Waiting for the game's own objects");                 /* nothing here needs the script engine */
  int r=eng_boot(base_,&p);if(r){snprintf(m,sizeof m,"Script mods and Unreal graphics settings didn't start: %s (step %d).",*eng_why?eng_why:"no reason given",-r);tell(m);}
  return 0;
}
int main(void){
  K_IN; base_=(uint8_t*)kernel_dynlib_mapbase_addr(getpid(),0); K_OUT; pthread_t t;pthread_attr_t a;pthread_attr_init(&a);pthread_attr_setstacksize(&a,1<<20);pthread_attr_setdetachstate(&a,PTHREAD_CREATE_DETACHED);
  if(base_)pthread_create(&t,&a,engine,0);
  for(;;)sleep(3600);       /* nexHEN gave us a thread of our own; it stays here so the exit path never runs */
}
