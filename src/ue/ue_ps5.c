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
static int root_=-1, game_=-1;
/* A game may not open files outside its own box, even from a folder handle. raise_ is the least that works on this console:
 * 0 nothing, 1 file rights, 2 also the system user, 3 also the real root. Only raised around a single file call, always put back. */
static int raise_; static __thread int saved_errno;
static struct { uint64_t id; uint8_t caps[16]; uid_t uid; intptr_t dir; int on; } own_;
static void f_in(void){
  K_IN; own_.on=0; if(!raise_)return; pid_t me=getpid(); static const uint8_t all[16]={255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255};
  own_.id=kernel_get_ucred_authid(me); if(!own_.id||kernel_get_ucred_caps(me,own_.caps))return; own_.uid=kernel_get_ucred_uid(me); own_.dir=raise_>2?kernel_get_proc_rootdir(me):0; intptr_t top=own_.dir?kernel_get_root_vnode():0;
  own_.on=raise_; kernel_set_ucred_caps(me,all); kernel_set_ucred_authid(me,0x4801000000000013ull); if(raise_>1)kernel_set_ucred_uid(me,0); if(top)kernel_set_proc_rootdir(me,top); else own_.dir=0;
}
static void f_out(void){
  saved_errno=errno; if(own_.on){ pid_t me=getpid(); if(own_.dir)kernel_set_proc_rootdir(me,own_.dir); if(own_.on>1)kernel_set_ucred_uid(me,own_.uid); kernel_set_ucred_authid(me,own_.id); kernel_set_ucred_caps(me,own_.caps); own_.on=0; } K_OUT; errno=saved_errno;
}
int plat_raised(void){return raise_;}
/* can we list our folder and write in it? */
static int f_try(int*err){
  int n=0,w=0; f_in(); int d=openat(root_,".",O_RDONLY|O_DIRECTORY); DIR*D=d>=0?fdopendir(d):0; if(!D)*err=errno; struct dirent*e; while(D&&(e=readdir(D)))n+=e->d_name[0]!='.'; if(D)closedir(D);
  int f=openat(root_,"started",O_RDWR|O_CREAT,0666); if(f>=0){w=1;fchmod(f,0666);close(f);}else *err=errno; f_out(); return n&&w;
}
double plat_now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec/1e9;}
void plat_notify(const char*m){struct{char pad[45];char msg[3075];}r;memset(&r,0,sizeof r);strncpy(r.msg,m,sizeof r.msg-1);sceKernelSendNotificationRequest(0,&r,sizeof r,0);}
/* The game can't see /data. Borrow the real root for one open, then work from that folder handle. */
static int open_root(void){
  int fd=open("/data/madhouse/ue",O_RDONLY|O_DIRECTORY); if(fd>=0)return fd;
  K_IN; pid_t me=getpid(); intptr_t old=kernel_get_proc_rootdir(me),top=kernel_get_root_vnode();
  if(old&&top&&!kernel_set_proc_rootdir(me,top)){ fd=open("/data/madhouse/ue",O_RDONLY|O_DIRECTORY); kernel_set_proc_rootdir(me,old); } K_OUT; return fd;
}
/* The channel's pipe points at system memory after use, and the console frees what a closing pipe points at. Hold one extra
 * reference so closing the game never tears it down. nexHEN does this too since December 2026; then there is nothing to do. */
static void keep_pipe(void){
  payload_args_t*a=payload_get_args(); if(!a||!a->rwpipe)return; K_IN; pid_t me=getpid(); unsigned long fdp=kernel_get_proc_filedesc(me),tab=0,file=0; unsigned short type=0; unsigned flag=0,count=0;
  if(fdp&&!kernel_copyout(fdp,&tab,8)&&tab&&!kernel_copyout(tab+8+0x30*a->rwpipe[0],&file,8)&&file&&!kernel_copyout(file+0x20,&type,2)&&!kernel_copyout(file+0x24,&flag,4)&&!kernel_copyout(file+0x28,&count,4)&&type==3&&flag==3&&count==1){count=2;kernel_copyin(&count,file+0x28,4);}
  K_OUT; eng_log("channel: type %u, flags %x, count %u",type,flag,count);
}
/* PC mods don't care about upper and lower case in file names; the console does */
static void fix_case(const char*rel,char*out,size_t cap){
  char t[1100];snprintf(t,sizeof t,"%s",rel);out[0]=0;char*sv;
  for(char*p=strtok_r(t,"/",&sv);p;p=strtok_r(0,"/",&sv)){size_t k=strlen(out);char*add=p;char hit[256];struct stat st;char full[1400];snprintf(full,sizeof full,"%s%s%s",out,k?"/":"",p);
    if(fstatat(game_,full,&st,0)){int d=openat(game_,k?out:".",O_RDONLY|O_DIRECTORY);DIR*D=d>=0?fdopendir(d):0;if(D){struct dirent*e;while((e=readdir(D)))if(!strcasecmp(e->d_name,p)){snprintf(hit,sizeof hit,"%s",e->d_name);add=hit;break;}closedir(D);}else if(d>=0)close(d);}
    snprintf(out+k,cap-k,"%s%s",k?"/":"",add);}
}
static FILE*open_in(const char*rel,const char*m){
  char p[1400];fix_case(rel,p,sizeof p);int plus=strchr(m,'+')!=0,fl=m[0]=='w'?O_CREAT|O_TRUNC|(plus?O_RDWR:O_WRONLY):m[0]=='a'?O_CREAT|O_APPEND|(plus?O_RDWR:O_WRONLY):plus?O_RDWR:O_RDONLY;
  int fd=openat(game_,p,fl,0666);if(fd<0)return 0;struct stat st;if(!fstat(fd,&st)&&S_ISDIR(st.st_mode)){close(fd);errno=EISDIR;return 0;}
  if(fl&O_CREAT)fchmod(fd,0666);FILE*f=fdopen(fd,m);if(!f)close(fd);return f;
}
FILE*plat_open(const char*rel,const char*m){f_in();FILE*f=open_in(rel,m);f_out();return f;}
int plat_remove(const char*r){char p[1400];f_in();fix_case(r,p,sizeof p);int k=unlinkat(game_,p,0);f_out();return k;}
int plat_rename(const char*a,const char*b){char p[1400],q[1400];f_in();fix_case(a,p,sizeof p);fix_case(b,q,sizeof q);int k=renameat(game_,p,game_,q);f_out();return k;}
int plat_list(const char*r,void(*cb)(void*,const char*,int),void*u){   /* collect first: the callback runs with the game's own rights */
  char p[1400],*buf=0;size_t n=0,cap=0;f_in();fix_case(r,p,sizeof p);int d=openat(game_,p[0]?p:".",O_RDONLY|O_DIRECTORY);DIR*D=d>=0?fdopendir(d):0;if(!D){if(d>=0)close(d);f_out();return -1;}
  struct dirent*e;while((e=readdir(D))){if(e->d_name[0]=='.')continue;struct stat st;int dir=e->d_type==DT_DIR;if(e->d_type==DT_UNKNOWN&&!fstatat(dirfd(D),e->d_name,&st,0))dir=S_ISDIR(st.st_mode);
    size_t k=strlen(e->d_name)+2;if(n+k>cap){char*b=realloc(buf,cap=(n+k)*2);if(!b)break;buf=b;}buf[n]=dir;memcpy(buf+n+1,e->d_name,k-1);n+=k;}
  closedir(D);f_out();for(size_t i=0;i<n;i+=strlen(buf+i+1)+2)cb(u,buf+i+1,buf[i]);free(buf);return 0;}
static int has(const char*r){struct stat a;f_in();int k=!fstatat(game_,r,&a,0);f_out();return k;}
/* Controller: the game has already opened it, so ask for its handle and read the current state */
static int(*pad_handle)(int,int,int),(*pad_state)(int,void*),(*pad_user)(int*);
static void pad_find(void){pad_handle=(void*)plat_sym("libScePad.sprx","scePadGetHandle");pad_state=(void*)plat_sym("libScePad.sprx","scePadReadState");pad_user=(void*)plat_sym("libSceUserService.sprx","sceUserServiceGetInitialUser");if(!pad_handle||!pad_state||!pad_user)eng_log("the controller can't be read in this game");}
int plat_pad(eng_pad*o){
  static int h=-1;static double next; int(*handle)(int,int,int)=pad_handle,(*state)(int,void*)=pad_state,(*user)(int*)=pad_user;
  if(!handle||!state||!user)return -1; if(h<0){int u;if(plat_now()<next)return -1;next=plat_now()+1;if(user(&u)||(h=handle(u,0,0))<0)return -1;}
  union{uint8_t b[512];uint32_t w;}d;memset(&d,0,sizeof d);if(state(h,&d)){h=-1;return -1;} if(!d.b[76]||d.w>>31){o->buttons=0;o->touch=0;return 0;}
  static const struct{uint32_t p,o;}M[]={{0x10,B_UP},{0x40,B_DOWN},{0x80,B_LEFT},{0x20,B_RIGHT},{0x4000,B_CROSS},{0x2000,B_CIRCLE},{0x8000,B_SQUARE},{0x1000,B_TRIANGLE},{0x400,B_L1},{0x800,B_R1},{0x100,B_L2},{0x200,B_R2},{2,B_L3},{4,B_R3},{8,B_OPTIONS},{0x100000,B_PAD}};
  o->buttons=0;for(size_t i=0;i<sizeof M/sizeof*M;i++)if(d.w&M[i].p)o->buttons|=M[i].o; o->touch=d.b[52]>0; return 0;
}
void*plat_sym(const char*lib,const char*name){uint32_t h;void*r=0;K_IN;pid_t p=getpid();if(!kernel_dynlib_handle(p,lib,&h))r=(void*)kernel_dynlib_dlsym(p,h,name);K_OUT;return r;}
int plat_poke(void*at,uint64_t v){K_IN;pid_t p=getpid();intptr_t pg=(intptr_t)at&~0x3FFFll;if(!kernel_mprotect(p,pg,0x4000,3))*(volatile uint64_t*)at=v;else mdbg_copyin(p,&v,(intptr_t)at,8);K_OUT;return*(volatile uint64_t*)at==v?0:-1;}
void*plat_gpumem(size_t n,size_t al){
  K_IN; pid_t p=getpid();uint32_t h=1;if(!kernel_dynlib_dlsym(p,h,"sceKernelMapDirectMemory"))h=0x2001; uint64_t(*size)(void)=(void*)kernel_dynlib_dlsym(p,h,"sceKernelGetDirectMemorySize");int(*get)(int64_t,int64_t,uint64_t,uint64_t,int,int64_t*)=(void*)kernel_dynlib_dlsym(p,h,"sceKernelAllocateDirectMemory");int(*map)(void**,uint64_t,int,int,int64_t,uint64_t)=(void*)kernel_dynlib_dlsym(p,h,"sceKernelMapDirectMemory"); K_OUT;
  int64_t off=0;void*va=0;if(!size||!get||!map||get(0,(int64_t)size(),n,al,3,&off)||map(&va,n,0x33,0,off,al))return 0;return va;}
long plat_mtime(const char*r){char p[1400];struct stat st;f_in();fix_case(r,p,sizeof p);int k=fstatat(game_,p,&st,0);f_out();return k?-1:(long)(st.st_mtime*7+st.st_size);}
static uint8_t*base_;
static int readable(const void*p,size_t n){static int f[2]={-1,-1};if(f[0]<0&&pipe(f))return 0;char j[64];if(n>64)n=64;ssize_t w=write(f[1],p,n);if(w<=0)return 0;read(f[0],j,w);return 1;}
static void*engine(void*x){
  (void)x;root_=open_root();if(root_<0){klog_printf("[madhouse] can't reach /data/madhouse/ue\n");plat_notify("MADHOUSE: script mods couldn't reach their files.");return 0;}
  int err=0; char m[200]; for(raise_=0;raise_<4&&!f_try(&err);raise_++); klog_printf("[madhouse] file rights %d, last error %d\n",raise_,err);
  if(raise_>3){raise_=0;snprintf(m,sizeof m,"MADHOUSE is in the game, but the PS5 won't let it open its files (code %d). Nothing was changed.",err);plat_notify(m);return 0;}
  /* sign in, so MADHOUSE knows it worked; never run twice in one game */
  { struct timeval tv={0,0};size_t z=sizeof tv;sysctlbyname("kern.boottime",&tv,&z,0,0);char t[80]="";int was=0,twice=0;long long b=0;f_in();int f=openat(root_,"started",O_RDWR|O_CREAT,0666);if(f>=0){ssize_t k=read(f,t,sizeof t-1);t[k>0?k:0]=0;twice=sscanf(t,"%d %lld",&was,&b)==2&&was==(int)getpid()&&llabs(b-(long long)tv.tv_sec)<600;
      if(!twice){int n=snprintf(t,sizeof t,"%d %lld\n",(int)getpid(),(long long)tv.tv_sec);if(ftruncate(f,0)||pwrite(f,t,n,0)!=n)klog_printf("[madhouse] can't sign in (%d)\n",errno);fchmod(f,0666);}close(f);}f_out(); if(twice)return 0;}
  /* The right profile is the one whose pointers match the game in memory. The game may still be settling, so look for a while.
   * A different version agrees nowhere; one pointer the game changed itself is no reason to stop. */
  static ue_profile p;int found=0,seen=0,best=0,of=0;
  for(int go=0;go<60&&!found;go++){ if(go)usleep(500000); seen=0;
    static char names[64][64];int nn=0; f_in(); int d=openat(root_,".",O_RDONLY|O_DIRECTORY);DIR*D=d>=0?fdopendir(d):0;struct dirent*e; while(D&&nn<64&&(e=readdir(D)))if(e->d_name[0]!='.'&&strlen(e->d_name)<64)strcpy(names[nn++],e->d_name); if(D)closedir(D); f_out();
    for(int q=0;q<nn&&!found;q++){char n[300],t[2048];snprintf(n,sizeof n,"%s/profile.txt",names[q]);f_in();int f=openat(root_,n,O_RDONLY);ssize_t k=f>=0?read(f,t,sizeof t-1):-1;if(f>=0)close(f);f_out();if(k<=0)continue;t[k]=0;if(ue_profile_parse(t,&p))continue;
      int same=0;for(int i=0;i<p.nck;i++)same+=readable(base_+p.ck_at[i],8)&&*(uint8_t**)(base_+p.ck_at[i])==base_+p.ck_to[i];
      seen++; if(same>=best){best=same;of=p.nck;}
      if(p.nck&&same*4>=p.nck*3){f_in();game_=openat(root_,names[q],O_RDONLY|O_DIRECTORY);f_out();found=game_>=0;}}}
  if(!found){snprintf(m,sizeof m,seen?"MADHOUSE: this game doesn't match its saved notes (%d of %d). In MADHOUSE, press Read again on the game's page.":"MADHOUSE: there are no notes about this game yet (code %d-%d).",seen?best:raise_,seen?of:err);plat_notify(m);return 0;}
  /* after a restart nothing runs until MADHOUSE has been opened again, unless the player asked for that */
  { struct timeval tv={0,0};size_t z=sizeof tv;char t[40]="";f_in();int f=openat(root_,"boot",O_RDONLY);if(f>=0){ssize_t k=read(f,t,sizeof t-1);if(k<0)t[0]=0;close(f);}f_out();long long was=atoll(t);
    if(was&&!sysctlbyname("kern.boottime",&tv,&z,0,0)&&tv.tv_sec&&llabs(was-(long long)tv.tv_sec)>600&&!has("auto")){plat_notify("The PS5 restarted, so script mods and picture settings are off. Open MADHOUSE to turn them back on.");return 0;}}
  eng_openlog(); eng_log("MADHOUSE's part is in the game (file rights %d, %d of %d points match)",raise_,best,of); keep_pipe(); pad_find(); if(has("files/display.txt")){eng_log("picture and frame rate: starting");gfx_start(base_,&p);}
  if(!has("scripts-on"))return 0;          /* nothing here needs the script engine */
  int r=eng_boot(base_,&p);if(r){snprintf(m,sizeof m,"MADHOUSE: script mods are off in this game (step %d).",-r);plat_notify(m);}
  return 0;
}
int main(void){
  K_IN; base_=(uint8_t*)kernel_dynlib_mapbase_addr(getpid(),0); K_OUT; pthread_t t;pthread_attr_t a;pthread_attr_init(&a);pthread_attr_setstacksize(&a,1<<20);pthread_attr_setdetachstate(&a,PTHREAD_CREATE_DETACHED);
  if(base_)pthread_create(&t,&a,engine,0);
  for(;;)sleep(3600);       /* nexHEN gave us a thread of our own; it stays here so the exit path never runs */
}
