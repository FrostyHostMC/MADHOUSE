/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* When the game goes down: write what the scripts were doing into the log, then let the console handle the crash as always. */
#include <signal.h>
static struct{const u8*f;const void*o;const char*m;double t;}cr_[16]; static volatile unsigned crn_;
static inline void crumb(const u8*f,const void*o,const char*m){unsigned i=crn_++&15;cr_[i].f=f;cr_[i].o=o;cr_[i].m=m;cr_[i].t=plat_now();incall_++;}
static struct sigaction was_[4]; static const int SG_[4]={SIGSEGV,SIGBUS,SIGILL,SIGFPE}; static volatile int down_; static char cb_[6000]; static int cn_;
static void cput(const char*f,...){va_list a;va_start(a,f);int k=vsnprintf(cb_+cn_,sizeof cb_-cn_,f,a);va_end(a);if(k>0)cn_=cn_+k<(int)sizeof cb_?cn_+k:(int)sizeof cb_-1;}
static void cwhere(u64 v){u64 e=(u64)G.base,m=(u64)&cwhere;if(e&&v>=e&&v-e<0x30000000)cput(" game+%llx",(unsigned long long)(v-e));else if((v>m?v-m:m-v)<0x400000)cput(" madhouse%+lld",(long long)(v-m));}
static void crashed(int sig,siginfo_t*si,void*uc){
  int k=0;while(k<3&&SG_[k]!=sig)k++; if(__sync_fetch_and_add(&down_,1)){for(int i=0;i<4;i++)sigaction(SG_[i],&was_[i],0);return;}
  int mine=G.tid&&pthread_equal(pthread_self(),G.tid); double now=plat_now(); lua_State*L=G.L; const char*src="?"; int line=0;
  cput("\n==== the game crashed (signal %d at %p), on %s\n",sig,si?si->si_addr:0,mine?"the thread scripts run on":"another thread of the game");
  if(mine&&L&&G.busy){cput("a script was running:\n");lua_Debug d;int first=1;for(int i=0;i<24&&lua_getstack(L,i,&d);i++){lua_getinfo(L,"Sl",&d);if(d.currentline<0)continue;cput("  %s:%d\n",d.short_src,d.currentline);if(first&&d.short_src[0]!='['){first=0;src=d.source;line=d.currentline;}}}else cput("no script was running at that moment\n");
  if(mine&&incall_)cput("it was inside a function of the game (the newest one below)\n"); {int B=cn_;cput("code:");u64*q=(u64*)uc;for(int i=0;i<160&&((i&63)||ok(q+i,512));i++)cwhere(q[i]);cput("\nstack:");u64*sp=(u64*)__builtin_frame_address(0);int c=0;for(int i=0;i<2400&&c<60&&cn_-B<3200;i++){if(!(i&63)&&!ok(sp+i,512))break;int b=cn_;cwhere(sp[i]);c+=cn_>b;}cput("\n");}
  cput("last functions scripts asked for:\n"); plat_note(cb_,cn_,0);   /* what is safe goes out first; names come from game memory */
  cn_=0; for(unsigned i=0;i<12&&i<crn_;i++){unsigned j=(crn_-1-i)&15;char b[600]="?";if(cr_[j].m)snprintf(b,sizeof b,"%s",cr_[j].m);else if(cr_[j].f){int s=G.safe;G.safe=1;path_of((u8*)cr_[j].f,b,sizeof b);G.safe=s;}cput("  %.3f s before: %s on %p\n",now-cr_[j].t,b,cr_[j].o);}
  cput("====\n");
  char m[300]="";if(line){const char*p=strstr(src,"Mods/");p=p?p+5:src;snprintf(m,sizeof m,"The game crashed while a script was running: %.150s, line %d. Save a report below and send it.",p,line);}else snprintf(m,sizeof m,"The game crashed. Script mods were on, but none was running at that moment. Save a report below.");
  plat_note(cb_,cn_,m); for(int i=0;i<4;i++)sigaction(SG_[i],&was_[i],0);
}
static void crash_watch(void){struct sigaction a;memset(&a,0,sizeof a);a.sa_sigaction=crashed;a.sa_flags=SA_SIGINFO|SA_NODEFER;sigemptyset(&a.sa_mask);int k=0;for(int i=0;i<4;i++){if(sigaction(SG_[i],0,&was_[i])){k++;continue;}if(was_[i].sa_handler!=SIG_DFL){eng_log("the game handles signal %d itself",SG_[i]);continue;}if(sigaction(SG_[i],&a,0))k++;}if(k)eng_log("crash notes aren't possible here (%d)",errno);}
