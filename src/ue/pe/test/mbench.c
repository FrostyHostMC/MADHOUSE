#define _GNU_SOURCE
#include <dlfcn.h>
#include <link.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <dirent.h>
#include <stdarg.h>
#include <unistd.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <asm/prctl.h>
#include <sys/syscall.h>
#include "ue/engine.h"
#include "ue/pe/pe.h"
static char ROOT[200]; static u8*img; static size_t imgn; volatile unsigned bench_pad; int fetched;
double plat_now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec/1e9;} void eng_log(const char*f,...){va_list a;va_start(a,f);vprintf(f,a);va_end(a);puts("");fflush(stdout);} void box_say(const char*s){printf("SAY %s\n",s);} extern double tz; int plat_pad(eng_pad*o){double t=plat_now()-tz;memset(o,0,sizeof *o); if((t>3&&t<3.2)||(t>3.6&&t<3.8)){o->touch=1;o->tx=900;o->ty=500;o->buttons=B_TRIANGLE;} if(t>4.2&&t<5.2){double k=(t-4.2)>.8?1:(t-4.2)/.8;o->touch=1;o->tx=960-(int)(k*(640-78)*1.5);o->ty=900-(int)(k*(360-97)*1.5);} if(t>5.4&&t<5.6)o->buttons=B_PAD;return 0;}
static u32 pages[3][1280*720];static int nx,shw=-1,calls;double tz; u32*gfx_page(int*w,int*h){*w=1280;*h=720;return pages[nx];} void gfx_show(int on){calls++;if(!on){shw=-1;return;}shw=nx;nx=(nx+1)%3;} static void dump(const char*f){printf("%s shown %d calls %d\n",f,shw,calls);FILE*o=fopen(f,"wb");fprintf(o,"P6 1280 720 255\n");for(int i=0;i<1280*720;i++){u32 v=shw<0?0:pages[shw][i];int a=v>>24,x=i%1280,y=i/1280;int bg=((x>>5^y>>5)&1)?70:110;for(int c=0;c<3;c++){int q=(v>>(8*c)&255)+bg*(255-a)/255;fputc(q>255?255:q,o);}}fclose(o);}

static void full(const char*r,char*p){snprintf(p,900,"%s/%s",ROOT,r);} char*plat_get(const char*r,size_t*n){char p[900];full(r,p);struct stat s;if(stat(p,&s)||!S_ISREG(s.st_mode))return 0;FILE*f=fopen(p,"rb");if(!f)return 0;char*b=malloc(s.st_size+1);size_t k=fread(b,1,s.st_size,f);b[k]=0;fclose(f);if(n)*n=k;return b;} int plat_put(const char*r,const void*d,size_t n){char p[900];full(r,p);for(char*q=p+strlen(ROOT)+1;(q=strchr(q,'/'));q++){*q=0;mkdir(p,0777);*q='/';}FILE*f=fopen(p,"wb");if(!f)return -1;fwrite(d,1,n,f);return fclose(f);} int plat_remove(const char*r){char p[900];full(r,p);return unlink(p);} int plat_rename(const char*a,const char*b){char p[900],q[900];full(a,p);full(b,q);return rename(p,q);} long plat_mtime(const char*r){char p[900];full(r,p);struct stat s;return stat(p,&s)||!S_ISREG(s.st_mode)?-1:(long)s.st_mtime;} int plat_list(const char*r,void(*cb)(void*,const char*,int),void*u){char p[900];full(r,p);DIR*d=opendir(p);if(!d)return -1;struct dirent*e;while((e=readdir(d)))if(e->d_name[0]!='.')cb(u,e->d_name,e->d_type==DT_DIR);closedir(d);return 0;}
int plat_exe(u32 a,void*to,u32 n){if(!img)return -1;fetched++;memset(to,0,n);if(a<imgn)memcpy(to,img+a,imgn-a<n?imgn-a:n);return 0;}
void*plat_exec(void*w,size_t n){void*p=mmap(w,n,7,MAP_PRIVATE|MAP_ANONYMOUS|(w?MAP_FIXED:0),-1,0);return p==MAP_FAILED?0:p;} void*plat_reserve(void*w,size_t n){void*p=mmap(w,n,0,MAP_PRIVATE|MAP_ANONYMOUS|MAP_NORESERVE,-1,0);return p==MAP_FAILED?0:p;} int plat_gs(void*t){unsigned long v;if(!t)return syscall(SYS_arch_prctl,ARCH_GET_GS,&v);return syscall(SYS_arch_prctl,ARCH_SET_GS,t);}
int plat_code_read(const void*a,void*o,size_t n){memcpy(o,a,n);return 0;} int plat_code_write(void*a,const void*f,size_t n){u64 p=(u64)a&~4095ull;mprotect((void*)p,8192,7);memcpy(a,f,n);return 0;}
static void exe(const char*f){FILE*h=fopen(f,"rb");if(!h)return;static u8 d[64<<20];size_t n=fread(d,1,sizeof d,h);(void)n;u32 pe=*(u32*)(d+60);imgn=*(u32*)(d+pe+80);img=calloc(1,imgn);memcpy(img,d,*(u32*)(d+pe+84));u8*s=d+pe+24+*(u16*)(d+pe+20);for(int i=0;i<*(u16*)(d+pe+6);i++,s+=40){u32 v=*(u32*)(s+8),r=*(u32*)(s+16);memcpy(img+*(u32*)(s+12),d+*(u32*)(s+20),v<r?v:r);}}
int main(int c,char**v){
  setvbuf(stdout,0,_IOLBF,0);snprintf(ROOT,sizeof ROOT,"%s",v[1]); if(c>3)exe(v[3]); void*h=dlopen(v[2],RTLD_NOW);if(!h){puts(dlerror());return 1;} struct link_map*lm;dlinfo(h,RTLD_DI_LINKMAP,&lm); struct stat s;stat(v[2],&s);
  void(*tick)(int)=dlsym(h,"game_tick");int(*get)(int)=dlsym(h,"game_get");const char*(*txt)(void)=dlsym(h,"game_text");double(*many)(void)=dlsym(h,"game_many");void(*sp)(float)=dlsym(h,"game_sp");(void)txt;(void)sp;
  if(tick){tick(1);printf("BEFORE money %d health %d speed %d many %.1f\n",get(0),get(1),get(2),many());} int r=pe_start((u8*)lm->l_addr,0x40000,"PC");printf("START %d\n",r); tz=plat_now();struct timespec c0;while(plat_now()-tz<2.8)usleep(9000);dump("a.ppm");while(plat_now()-tz<3.5)usleep(9000);dump("b.ppm");while(plat_now()-tz<5.9)usleep(9000);dump("c.ppm");clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&c0);printf("cpu %.2fs for %d frames\n",c0.tv_sec+c0.tv_nsec/1e9,calls);double t0=plat_now();while(plat_now()-t0<(c>4?atof(v[4]):1.5))usleep(20000);
  if(tick){printf("READY money %d health %d speed %d\n",get(0),get(1),get(2));tick(2);printf("AFTER money %d health %d many %.1f\n",get(0),get(1),many());const char*q=strstr(txt(),"my_plugin_script");printf("script name reached the game: %s\n",q?"yes":"no");q=0;for(const char*z=txt();(z=strstr(z,"script_answer="));z++)q=z;printf("callback %.20s\n",q?q:"none");t0=plat_now();for(int i=0;i<200;i++)tick(3);printf("200 ticks %.1f ms, fetched %d\n",(plat_now()-t0)*1000,fetched);}
  return 0;}
