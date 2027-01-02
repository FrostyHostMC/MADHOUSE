/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
#include "engine.h"
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <pthread.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <math.h>
#include "lua/lua.h"
#include "lua/lauxlib.h"
#include "lua/lualib.h"
#ifdef ASCII_CTYPE      /* the system's own look a table up through a thread variable this target lacks */
#include <ctype.h>
#undef isalpha
#undef isdigit
#undef isalnum
#undef isspace
#undef isxdigit
#undef isupper
#undef islower
#undef isprint
#undef tolower
#undef toupper
static inline int c_up(int c){return c>='A'&&c<='Z';} static inline int c_lo(int c){return c>='a'&&c<='z';} static inline int c_di(int c){return c>='0'&&c<='9';}
static inline int c_al(int c){return c_up(c)||c_lo(c);} static inline int c_an(int c){return c_al(c)||c_di(c);} static inline int c_pr(int c){return c>31&&c<127;} static inline int c_pu(int c){return c>32&&c<127&&!c_an(c);}
#undef ispunct
#undef iscntrl
#define iscntrl(c) ((int)(c)<32||(int)(c)==127)
#define ispunct(c) c_pu(c)
#define isalpha(c) c_al(c)
#define isdigit(c) c_di(c)
#define isalnum(c) c_an(c)
static inline int c_sp(int c){return c==' '||(c>=9&&c<=13);}
#define isspace(c) c_sp(c)
static inline int c_xd(int c){return c_di(c)||((c|32)>='a'&&(c|32)<='f');}
#define isxdigit(c) c_xd(c)
#define isupper(c) c_up(c)
#define islower(c) c_lo(c)
#define isprint(c) c_pr(c)
static inline int c_tl(int c){return c_up(c)?c+32:c;} static inline int c_tu(int c){return c_lo(c)?c-32:c;}
#define tolower(c) c_tl(c)
#define toupper(c) c_tu(c)
#endif

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
#define RD(T,p,o) (*(T*)((u8*)(p)+(o)))
#define PTR(p,o) RD(u8*,p,o)

/* ---------- state ---------- */
static struct {
  u8 *base; ue_profile f; int pipe[2]; int safe;      /* safe=1: check memory before every read */
  int super,children,cprops,size,cdo,fnext;           /* UStruct / UField */
  int ffname,ffnext,dim,esz,pflags,poff,sub;          /* FField / FProperty */
  pthread_t tid; int ready;
  lua_State *L; int busy; double t0,limit;
} G;
volatile int ld_at=-1; char ld_what[64]; void ld_step(int at,const char*w){if(at<=ld_at)return;snprintf(ld_what,sizeof ld_what,"%s",w);__sync_synchronize();ld_at=at;}
const char *eng_why=""; volatile int eng_lifted;
static int logged; static double log0;
void eng_openlog(void){ if(!log0)log0=plat_now(); }
void eng_log(const char *fmt, ...){
  if(!log0||logged>20000) return; char b[4400]; int k=snprintf(b,64,"[%8.2f] ",plat_now()-log0);
  va_list a; va_start(a,fmt); int n=vsnprintf(b+k,sizeof b-k-1,fmt,a); va_end(a); if(n<0)return; n+=k; if(n>(int)sizeof b-2)n=sizeof b-2; b[n++]='\n'; plat_log(b,n);
  if(++logged==20000){static const char e[]="log is full; nothing more is written this session\n";plat_log(e,sizeof e-1);}
}
/* The kernel refuses to copy from bad memory instead of crashing us */
static int ok(const void *p,size_t n){
  if((u64)p<0x10000||(u64)p>>47) return 0;
  if(!G.safe) return 1;
  char junk[256]; if(n>sizeof junk)n=sizeof junk;
  ssize_t w=write(G.pipe[1],p,n); if(w<=0) return 0;
  while(w>0){ssize_t r=read(G.pipe[0],junk,w);if(r<=0)break;w-=r;}
  return 1;
}

/* ---------- names ---------- */
static int utf8(char *o,u32 c){
  if(c<0x80){o[0]=c;return 1;} if(c<0x800){o[0]=0xC0|c>>6;o[1]=0x80|(c&63);return 2;}
  if(c<0x10000){o[0]=0xE0|c>>12;o[1]=0x80|((c>>6)&63);o[2]=0x80|(c&63);return 3;}
  o[0]=0xF0|c>>18;o[1]=0x80|((c>>12)&63);o[2]=0x80|((c>>6)&63);o[3]=0x80|(c&63);return 4;
}
static int from16(const u16 *s,int n,char *o,int cap){
  int k=0; for(int i=0;i<n&&k<cap-5;i++){u32 c=s[i]; if(c>=0xD800&&c<0xDC00&&i+1<n&&s[i+1]>=0xDC00&&s[i+1]<0xE000)c=0x10000+((c-0xD800)<<10)+(s[++i]-0xDC00); k+=utf8(o+k,c);} o[k]=0; return k;
}
static int name_raw(u32 id,char *o,int cap){
  o[0]=0; u32 b=id>>16; if(b>=8192) return 0;
  u8 **blk=(u8**)(G.base+G.f.names+G.f.nblk); u8 *p=blk[b]; if(!ok(p,2)) return 0;
  p+=(id&0xFFFF)*2; if(!ok(p,2)) return 0;
  u16 h=RD(u16,p,0); int n=h>>6; if(n>1023||!ok(p+2,(size_t)n<<(h&1))) return 0;
  if(h&1) return from16((u16*)(p+2),n,o,cap);
  if(n>=cap)n=cap-1; memcpy(o,p+2,n);o[n]=0; return n;
}
static int name_text(const void *fn,char *o,int cap){
  int n=name_raw(RD(u32,fn,0),o,cap); u32 num=RD(u32,fn,4); if(num&&n<cap-12)n+=sprintf(o+n,"_%u",num-1); return n;
}
/* ---------- objects: vtable 0, flags 8, index C, class 10, name 18, outer 20 ---------- */
#define O_FLAGS(o) RD(u32,o,8)
#define O_INDEX(o) RD(int,o,0xC)
#define O_CLASS(o) PTR(o,0x10)
#define O_NAME(o)  ((u8*)(o)+0x18)
#define O_OUTER(o) PTR(o,0x20)
static int nobj(void){ u8 *a=G.base+G.f.items; int mx=RD(int,a,0x10),n=RD(int,a,0x14); return PTR(a,0)&&n>0&&n<=mx?n:0; }
#define OAT G.f.obj_at
#define IFL (OAT?4:8)       /* an entry: object, flags; since 5.6 count, flags, object. The serial number stays at 0x10 */
static u8 *item(int i){ u8 *c=((u8**)PTR(G.base,G.f.items))[i>>16]; return c?c+(size_t)(i&0xFFFF)*G.f.stride:0; }
static u8 *obj_at(int i){ u8*t=item(i); if(!t||!ok(t,16))return 0; u8*o=PTR(t,OAT); return o&&ok(o,0x28)?o:0; }
#define DEADFLAGS 0x10200000u   /* unreachable, or marked as garbage */
static int alive(void *o,int i){
  if(!o||i<0||i>=nobj()) return 0; u8*t=item(i); return t&&PTR(t,OAT)==(u8*)o&&!(RD(u32,t,IFL)&DEADFLAGS);
}
static int is_named(u8*o,const char*s){char b[256];if(!ok(o,0x28))return 0;name_text(O_NAME(o),b,sizeof b);return !strcmp(b,s);}
static int cls_named(u8*o,const char*s){return ok(o,0x28)&&ok(O_CLASS(o),0x28)&&is_named(O_CLASS(o),s);}
static u8 *slow_find(const char*name,const char*cls){
  for(int i=0,n=nobj();i<n;i++){u8*o=obj_at(i);if(o&&is_named(o,name)&&cls_named(o,cls))return o;} return 0;
}
static u8 *super_of(u8*c){return PTR(c,G.super);}
static int child_of(u8*c,u8*want){for(int d=0;c&&d<64;c=super_of(c),d++)if(c==want)return 1;return 0;}

/* ---------- learn the layout from things every Unreal game contains ---------- */
static int probe_layout(void){
  u8 *obj=slow_find("Object","Class"),*act=slow_find("Actor","Class"),*pawn=slow_find("Pawn","Class");
  u8 *vec=slow_find("Vector","ScriptStruct"),*tf=slow_find("Transform","ScriptStruct"),*qt=slow_find("Quat","ScriptStruct");
  if(!obj||!act||!pawn||!vec||!tf||!qt) return -1;
  char b[256]; G.super=0;
  for(int o=0x28;o<0xA0&&!G.super;o+=8) if(PTR(pawn,o)==act&&PTR(act,o)==obj) G.super=o;
  if(!G.super) return -2;
  G.children=0; for(int o=0x28;o<0xC0&&!G.children;o+=8){u8*p=PTR(act,o); if(ok(p,0x40)&&cls_named(p,"Function")&&O_OUTER(p)==act){
    for(int k=0x28;k<0x40&&!G.children;k+=8){u8*q=PTR(p,k); if(ok(q,0x40)&&cls_named(q,"Function")&&O_OUTER(q)==act){G.fnext=k;G.children=o;}}}}
  if(!G.children) return -3;
  u8 *x=0,*y=0,*z=0; G.cprops=0;
  for(int o=0x28;o<0xC0&&!G.cprops;o+=8){u8*q=PTR(vec,o); if(!ok(q,0x80))continue;
    for(int n=0x10;n<0x48&&!G.cprops;n+=4){ if(!name_raw(RD(u32,q,n),b,sizeof b)||strcmp(b,"X"))continue;
      for(int m=0x10;m<0x40;m+=8){y=PTR(q,m); if(ok(y,0x80)&&name_raw(RD(u32,y,n),b,sizeof b)&&!strcmp(b,"Y")){ z=PTR(y,m); if(ok(z,0x80)&&name_raw(RD(u32,z,n),b,sizeof b)&&!strcmp(b,"Z")){x=q;G.cprops=o;G.ffname=n;G.ffnext=m;break;}}}}}
  if(!G.cprops) return -4;
  G.dim=G.poff=G.size=G.sub=0; int e=0;
  for(int i=G.ffname+8;i<0x60&&!G.dim;i+=4){int s=RD(int,x,i+4); if(RD(int,x,i)==1&&(s==4||s==8)&&RD(int,y,i)==1&&RD(int,z,i)==1&&RD(int,y,i+4)==s&&RD(int,z,i+4)==s){G.dim=i;G.esz=i+4;e=s;}}
  if(!G.dim) return -5;
  G.pflags=(G.esz+4+7)&~7;
  for(int i=G.pflags+8;i<0x80&&!G.poff;i+=4) if(RD(int,x,i)==0&&RD(int,y,i)==e&&RD(int,z,i)==2*e)G.poff=i;
  if(!G.poff) return -6;
  for(int i=G.cprops+8;i<G.cprops+0x20&&!G.size;i+=4) if(RD(int,vec,i)==3*e)G.size=i;
  if(!G.size) return -7;
  for(u8*q=PTR(tf,G.cprops);q;q=PTR(q,G.ffnext)){name_raw(RD(u32,q,G.ffname),b,sizeof b); if(!strcmp(b,"Rotation")){for(int i=G.poff+4;i<0xC0&&!G.sub;i+=4) if(!(i&7)&&PTR(q,i)==qt)G.sub=i;}}
  if(!G.sub) return -8;
  G.cdo=0; u8*d=0; for(int i=0,n=nobj();i<n&&!d;i++){u8*o=obj_at(i);if(o&&O_CLASS(o)==act&&is_named(o,"Default__Actor"))d=o;}
  for(int i=G.size+4;d&&i<0x300&&!G.cdo;i+=4) if(!(i&7)&&ok(act+i,8)&&PTR(act,i)==d)G.cdo=i;
  return G.cdo?0:-9;
}

/* ---------- properties ---------- */
enum {K_BAD,K_BOOL,K_I8,K_I16,K_I32,K_I64,K_U8,K_U16,K_U32,K_U64,K_F32,K_F64,K_ENUM,K_OBJ,K_WEAK,K_SOFT,K_IFACE,K_NAME,K_STR,K_TEXT,K_STRUCT,K_ARRAY,K_MAP,K_SET,K_RAW,K_MULTI,K_DELE};
static const struct{const char*n;int k;}KN[]={{"BoolProperty",K_BOOL},{"Int8Property",K_I8},{"Int16Property",K_I16},{"IntProperty",K_I32},{"Int64Property",K_I64},{"ByteProperty",K_U8},{"UInt16Property",K_U16},{"UInt32Property",K_U32},{"UInt64Property",K_U64},{"FloatProperty",K_F32},{"DoubleProperty",K_F64},{"EnumProperty",K_ENUM},{"ObjectProperty",K_OBJ},{"ObjectPtrProperty",K_OBJ},{"ClassProperty",K_OBJ},{"ClassPtrProperty",K_OBJ},{"WeakObjectProperty",K_WEAK},{"SoftObjectProperty",K_SOFT},{"SoftClassProperty",K_SOFT},{"InterfaceProperty",K_IFACE},{"NameProperty",K_NAME},{"StrProperty",K_STR},{"TextProperty",K_TEXT},{"StructProperty",K_STRUCT},{"ArrayProperty",K_ARRAY},{"MapProperty",K_MAP},{"SetProperty",K_SET},{"MulticastInlineDelegateProperty",K_MULTI},{"DelegateProperty",K_DELE}};
static struct{u8*c;int k;}kc[64];
static int kind(u8*p){
  u8*c=PTR(p,8); u32 h=((u64)c>>4)%64; for(int i=0;i<64;i++,h=(h+1)%64){ if(kc[h].c==c)return kc[h].k; if(!kc[h].c)break; }
  char b[128]; name_raw(RD(u32,c,0),b,sizeof b); int k=K_RAW; for(size_t i=0;i<sizeof KN/sizeof*KN;i++)if(!strcmp(KN[i].n,b))k=KN[i].k;
  if(!kc[h].c){kc[h].c=c;kc[h].k=k;} return k;
}
static int prop_name(u8*p,char*o,int cap){return name_text(p+G.ffname,o,cap);}
static const char*prop_type(u8*p,char*o,int cap){name_raw(RD(u32,PTR(p,8),0),o,cap);return o;}
static int is_prop(u8*p){char b[64];if(!((u64)p>0x10000&&!((u64)p>>47)&&!((u64)p&7)))return 0;int s=G.safe;G.safe=1;int r=ok(p,0x60)&&ok(PTR(p,8),8)&&name_raw(RD(u32,PTR(p,8),0),b,sizeof b)>8&&strstr(b,"Property");G.safe=s;return r;}
/* the inner property sits at sub, or one slot later depending on version */
static u8*inner(u8*p){static int at=-1; if(at<0){if(is_prop(PTR(p,G.sub)))at=0;else if(is_prop(PTR(p,G.sub+8)))at=8;else return 0;}return PTR(p,G.sub+at);}
static u8*find_prop(u8*st,const char*n){
  char b[256]; for(int d=0;st&&d<64;st=super_of(st),d++)for(u8*p=PTR(st,G.cprops);p;p=PTR(p,G.ffnext)){prop_name(p,b,sizeof b);if(!strcasecmp(b,n))return p;} return 0;
}
static u8*find_func(u8*st,const char*n){
  char b[256]; for(int d=0;st&&d<64;st=super_of(st),d++)for(u8*f=PTR(st,G.children);f;f=PTR(f,G.fnext)){if(!cls_named(f,"Function")&&!cls_named(f,"DelegateFunction")&&!cls_named(f,"SparseDelegateFunction"))continue;name_text(O_NAME(f),b,sizeof b);if(!strcasecmp(b,n))return f;} return 0;
}
#define F_PSIZE(fnp) RD(u16,fnp,G.f.fflags+6)
#define CPF_PARM 0x80ull
#define CPF_OUT 0x100ull
#define CPF_RET 0x400ull
#define CPF_CONST 0x2ull
static u64 pflags(u8*p){return RD(u64,p,G.pflags);}
typedef void (*pe_t)(void*,void*,void*);
static inline void crumb(const u8*f,const void*o,const char*m); static volatile int incall_;
static void dispatch(u8*o,u8*f,void*parms){ crumb(f,o,0); ((pe_t)((void**)PTR(o,0))[G.f.pe_slot])(o,f,parms); incall_--; }
static void eng_free(void*p){ if(p) ((void(*)(void*))(G.base+G.f.fmem_free))(p); }

/* Unreal's own library functions do the jobs that would otherwise need more addresses */
static struct{u8*lib;u8*pad;u8*toname;u8*txlib;u8*totext;u8*fromtext;}Lb;
static int tail(u8*p){return RD(int,p,G.poff);}
/* memory from the game's own allocator, so the game may later grow or free it */
static void*eng_alloc(size_t n){
  if(!Lb.pad) return 0; u8 parm[128]={0}; u8*src=0,*cnt=0,*ret=0;
  for(u8*p=PTR(Lb.pad,G.cprops);p;p=PTR(p,G.ffnext)){int k=kind(p);if(pflags(p)&CPF_RET)ret=p;else if(k==K_STR)src=p;else if(k==K_I32)cnt=p;}
  if(!src||!cnt||!ret||F_PSIZE(Lb.pad)>sizeof parm) return 0;
  static const u16 one[2]={' ',0}; RD(const void*,parm,tail(src))=one; RD(int,parm,tail(src)+8)=2; RD(int,parm,tail(src)+12)=2;
  RD(int,parm,tail(cnt))=(int)(n/2+1); dispatch(Lb.lib,Lb.pad,parm);
  void*m=PTR(parm,tail(ret)); int got=RD(int,parm,tail(ret)+8); if(!m||(size_t)got*2<n){eng_free(m);return 0;} memset(m,0,n); return m;
}
static int to16(const char*s,size_t n,u16*o){
  int k=0; const u8*p=(const u8*)s,*e=p+n; while(p<e){u32 c=*p++; int m=c>=0xF0?3:c>=0xE0?2:c>=0xC0?1:0; if(m){c&=0x3F>>m;while(m--&&p<e&&(*p&0xC0)==0x80)c=c<<6|(*p++&63);} if(c>=0x10000){c-=0x10000;if(o){o[k]=0xD800+(c>>10);o[k+1]=0xDC00+(c&1023);}k+=2;}else{if(o)o[k]=c;k++;}} if(o)o[k]=0; return k;
}
static void str_set(u8*at,const char*s,size_t n){
  int len=to16(s,n,0); u16*m=len?eng_alloc((size_t)(len+1)*2):0; if(m)to16(s,n,m);
  RD(void*,at,0)=m; RD(int,at,8)=m?len+1:0; RD(int,at,12)=m?len+1:0;
}
static void push_str16(lua_State*L,u8*at){
  int n=RD(int,at,8); u16*s=RD(u16*,at,0); if(!s||n<=1||n>1<<24){lua_pushliteral(L,"");return;}
  char*b=malloc((size_t)n*3+8); int k=from16(s,n-1,b,n*3+8); lua_pushlstring(L,b,k); free(b);
}
static int name_make(const char*s,size_t n,u8 out[8]){
  memset(out,0,8); if(!Lb.toname||!n) return -1; if(n==4&&!strcasecmp(s,"None")) return 0;
  u8 parm[64]={0}; u8*in=0,*ret=0; for(u8*p=PTR(Lb.toname,G.cprops);p;p=PTR(p,G.ffnext)){if(pflags(p)&CPF_RET)ret=p;else in=p;}
  if(!in||!ret) return -1; u16*tmp=malloc((n+1)*2); int l=to16(s,n,tmp);
  RD(void*,parm,tail(in))=tmp;RD(int,parm,tail(in)+8)=l+1;RD(int,parm,tail(in)+12)=l+1; dispatch(Lb.lib,Lb.toname,parm); memcpy(out,parm+tail(ret),8); free(tmp); return 0;
}
static int path_of(u8*o,char*b,int cap){
  u8*ch[32];int n=0; for(;o&&n<32;o=O_OUTER(o))ch[n++]=o; int k=0; b[0]=0;
  for(int i=n-1;i>=0;i--){ if(i<n-1)k+=snprintf(b+k,cap-k,"%s",i==n-3?":":"."); if(k>=cap-300)break; k+=name_text(O_NAME(ch[i]),b+k,cap-k); } return k;
}
static u8*find_path(const char*path,int*idx){
  const char*sp=strrchr(path,' '); if(sp)path=sp+1; if(!*path)return 0;
  const char*nm=path; for(const char*q=path;*q;q++)if(*q=='.'||*q==':')nm=q+1;
  u8 id[8]; int have=!name_make(nm,strlen(nm),id); char b[2048];
  for(int i=0,n=nobj();i<n;i++){u8*o=obj_at(i); if(!o)continue; if(have){if(memcmp(O_NAME(o),id,8))continue;}else if(!is_named(o,nm))continue;
    path_of(o,b,sizeof b); 
    int same=1; const char*p=path,*q=b; for(;*p&&*q;p++,q++){char x=*p==':'?'.':*p,y=*q==':'?'.':*q; if((x|32)!=(y|32)){same=0;break;}} if(same&&!*p&&!*q){if(idx)*idx=i;return o;}}
  return 0;
}
static void find_libs(void){
  Lb.lib=find_path("/Script/Engine.Default__KismetStringLibrary",0); Lb.txlib=find_path("/Script/Engine.Default__KismetTextLibrary",0);
  if(Lb.lib){Lb.pad=find_func(O_CLASS(Lb.lib),"LeftPad");Lb.toname=find_func(O_CLASS(Lb.lib),"Conv_StringToName");}
  if(Lb.txlib){Lb.totext=find_func(O_CLASS(Lb.txlib),"Conv_StringToText");Lb.fromtext=find_func(O_CLASS(Lb.txlib),"Conv_TextToString");}
}

/* ---------- Lua values ---------- */
typedef struct{u8*p;int i;}UO; typedef struct{u8*p;u8*t;}US;  /* US: struct, array, map, set, param, property */
typedef struct{int k;int n;u8 b[1];}URAW;
#define MO "UObject"
#define MS "UScriptStruct"
#define MA "TArray"
#define MM "TMap"
#define MV "RemoteUnrealParam"
#define MP "Property"
#define MN "FName"
#define MR "RawValue"
#define MT "FText"
#define MD "MulticastDelegateProperty"
static void push_obj(lua_State*L,u8*o){UO*u=lua_newuserdatauv(L,sizeof*u,0);u->p=o;u->i=o?O_INDEX(o):-1;luaL_setmetatable(L,MO);}
static void push_two(lua_State*L,const char*mt,u8*p,u8*t,int own){own=own?lua_absindex(L,own):0;US*u=lua_newuserdatauv(L,sizeof*u,1);u->p=p;u->t=t;luaL_setmetatable(L,mt);if(own){lua_pushvalue(L,own);lua_setiuservalue(L,-2,1);}}
static void push_name(lua_State*L,const void*n){memcpy(lua_newuserdatauv(L,8,0),n,8);luaL_setmetatable(L,MN);}
static void push_raw(lua_State*L,const char*mt,int k,const void*p,int n){URAW*r=lua_newuserdatauv(L,sizeof*r+n,0);r->k=k;r->n=n;memcpy(r->b,p,n);luaL_setmetatable(L,mt);}
static u8*chk(lua_State*L,int i){UO*u=luaL_checkudata(L,i,MO);if(!alive(u->p,u->i))luaL_error(L,"this object no longer exists");return u->p;}
/* a view into an object is only good while that object lives */
static void chk_owner(lua_State*L,int i){
  i=lua_absindex(L,i); int top=lua_gettop(L); lua_pushvalue(L,i);
  for(int d=0;d<16;d++){ UO*u=luaL_testudata(L,-1,MO); if(u){if(!alive(u->p,u->i))luaL_error(L,"the object holding this value no longer exists");break;}
    if(lua_type(L,-1)!=LUA_TUSERDATA||lua_getiuservalue(L,-1,1)==LUA_TNONE)break; }
  lua_settop(L,top);
}
static US*chk2(lua_State*L,int i,const char*mt){US*u=luaL_checkudata(L,i,mt);chk_owner(L,i);return u;}
static u8*weak(const u8*a){int i=RD(int,a,0),s=RD(int,a,4);if(i<0||i>=nobj()||!s)return 0;u8*t=item(i);return t&&RD(int,t,0x10)==s?PTR(t,OAT):0;}

static void push_val(lua_State*L,u8*p,u8*a,int own){
  int sz=RD(int,p,G.esz); own=own?lua_absindex(L,own):0;
  switch(kind(p)){
  case K_BOOL:{u8*s=p+G.sub; lua_pushboolean(L,(a[s[1]]&s[3])!=0);break;}
  case K_I8:lua_pushinteger(L,RD(int8_t,a,0));break; case K_I16:lua_pushinteger(L,RD(int16_t,a,0));break; case K_I32:lua_pushinteger(L,RD(int,a,0));break;
  case K_I64:case K_U64:lua_pushinteger(L,RD(int64_t,a,0));break; case K_U8:lua_pushinteger(L,*a);break; case K_U16:lua_pushinteger(L,RD(u16,a,0));break; case K_U32:lua_pushinteger(L,RD(u32,a,0));break;
  case K_ENUM:lua_pushinteger(L,sz==1?*a:sz==2?RD(u16,a,0):sz==4?RD(int,a,0):RD(int64_t,a,0));break;
  case K_F32:lua_pushnumber(L,RD(float,a,0));break; case K_F64:lua_pushnumber(L,RD(double,a,0));break;
  case K_OBJ:case K_IFACE:{u8*o=PTR(a,0); push_obj(L,(u64)o&1?0:o);break;}
  case K_WEAK:push_obj(L,weak(a));break;
  case K_NAME:push_name(L,a);break;
  case K_STR:push_str16(L,a);lua_getfield(L,LUA_REGISTRYINDEX,"mh.fstring");lua_insert(L,-2);lua_call(L,1,1);break;
  case K_TEXT:push_raw(L,MT,K_TEXT,a,sz);break;
  case K_STRUCT:push_two(L,MS,a,PTR(p,G.sub),own);break;
  case K_ARRAY:push_two(L,MA,a,p,own);break;
  case K_MAP:case K_SET:push_two(L,MM,a,p,own);break;
  case K_MULTI:case K_DELE:if(sz==16){push_two(L,MD,a,p,own);break;} /* fall through */
  default:push_raw(L,MR,kind(p),a,sz);
  }
}
static void set_val(lua_State*L,u8*p,u8*a,int v);
static void set_struct(lua_State*L,u8*st,u8*a,int v){
  char b[256]; v=lua_absindex(L,v); US*u=luaL_testudata(L,v,MS); int n=RD(int,st,G.size);
  if(u){chk_owner(L,v);if(!child_of(u->t,st))luaL_error(L,"wrong kind of struct");memmove(a,u->p,n);return;}
  UO*o=luaL_testudata(L,v,MO); if(o&&!o->p)return;
  if(lua_isuserdata(L,v)&&luaL_testudata(L,v,MR)){URAW*r=lua_touserdata(L,v);if(r->n==n){memcpy(a,r->b,n);return;}}
  luaL_checktype(L,v,LUA_TTABLE); lua_pushnil(L);
  while(lua_next(L,v)){ if(lua_type(L,-2)==LUA_TSTRING){u8*p=find_prop(st,lua_tostring(L,-2)); if(!p){name_raw(RD(u32,O_NAME(st),0),b,sizeof b);luaL_error(L,"%s has no field %s",b,lua_tostring(L,-2));} set_val(L,p,a+RD(int,p,G.poff),-1);} lua_pop(L,1);}
}
static void arr_grow(lua_State*L,u8*a,int es,int want){
  int mx=RD(int,a,12),n=RD(int,a,8); if(want<=mx)return; int cap=want+want/2+4; u8*m=eng_alloc((size_t)cap*es); if(!m)luaL_error(L,"the game had no memory for this list");
  if(n)memcpy(m,PTR(a,0),(size_t)n*es); eng_free(PTR(a,0)); PTR(a,0)=m; RD(int,a,12)=cap;
}
static void set_val(lua_State*L,u8*p,u8*a,int v){
  int sz=RD(int,p,G.esz),k=kind(p); v=lua_absindex(L,v); US*pv=luaL_testudata(L,v,MV); if(pv){chk_owner(L,v);push_val(L,pv->t,pv->p,v);set_val(L,p,a,-1);lua_pop(L,1);return;}
  switch(k){
  case K_BOOL:{u8*s=p+G.sub; if(lua_toboolean(L,v)&&!(lua_isnumber(L,v)&&lua_tonumber(L,v)==0))a[s[1]]=(a[s[1]]&~s[3])|s[2];else a[s[1]]&=~s[3];break;}
  case K_F32:RD(float,a,0)=(float)luaL_checknumber(L,v);break; case K_F64:RD(double,a,0)=luaL_checknumber(L,v);break;
  case K_I8:case K_U8:case K_I16:case K_U16:case K_I32:case K_U32:case K_I64:case K_U64:case K_ENUM:{
    int64_t n=lua_isboolean(L,v)?lua_toboolean(L,v):lua_isinteger(L,v)?lua_tointeger(L,v):(int64_t)luaL_checknumber(L,v); memcpy(a,&n,sz>8?8:sz);break;}
  case K_OBJ:case K_WEAK:case K_IFACE:{u8*o=0; if(!lua_isnoneornil(L,v)&&!(lua_isinteger(L,v)&&!lua_tointeger(L,v))){UO*u=luaL_checkudata(L,v,MO);if(u->p)o=chk(L,v);}
    if(k==K_WEAK){RD(int,a,0)=o?O_INDEX(o):-1;RD(int,a,4)=o?RD(int,item(O_INDEX(o)),0x10):0; if(o&&!RD(int,a,4))luaL_error(L,"that object can't be stored as a weak reference yet");}
    else {PTR(a,0)=o; if(k==K_IFACE)PTR(a,8)=0;} break;}
  case K_NAME:{void*u=luaL_testudata(L,v,MN); if(u)memcpy(a,u,8);else{size_t n;const char*s=luaL_tolstring(L,v,&n);name_make(s,n,a);lua_pop(L,1);}break;}
  case K_STR:{size_t n;const char*s=luaL_tolstring(L,v,&n); eng_free(PTR(a,0)); str_set(a,s,n);lua_pop(L,1);break;}
  case K_TEXT:{URAW*r=luaL_testudata(L,v,MT); if(r&&r->n==sz){memcpy(a,r->b,sz);break;} luaL_error(L,"expected FText");break;}
  case K_STRUCT:set_struct(L,PTR(p,G.sub),a,v);break;
  case K_ARRAY:{u8*in=inner(p);int es=RD(int,in,G.esz),n=0; US*u=luaL_testudata(L,v,MA); if(u&&u->p==a)break;
    if(!u&&!lua_istable(L,v))luaL_error(L,"expected a list"); n=u?RD(int,chk2(L,v,MA)->p,8):(int)lua_rawlen(L,v);
    arr_grow(L,a,es,n); if(n)memset(PTR(a,0),0,(size_t)n*es); RD(int,a,8)=n;
    for(int i=0;i<n;i++){ if(u)push_val(L,inner(u->t),PTR(u->p,0)+(size_t)i*RD(int,inner(u->t),G.esz),v);else lua_rawgeti(L,v,i+1); set_val(L,in,PTR(a,0)+(size_t)i*es,-1);lua_pop(L,1);} break;}
  default:{URAW*r=luaL_testudata(L,v,MR); if(!r||r->n!=sz){char b[128];luaL_error(L,"%s can't be set from a script",prop_type(p,b,sizeof b));} memcpy(a,r->b,sz);}
  }
}

/* ---------- calling the game ---------- */
#include "crash.inc"
static int call_fn(lua_State*L,u8*o,u8*f,int first){
  int top=lua_gettop(L),sz=F_PSIZE(f); if(pthread_self()!=G.tid)return luaL_error(L,"wrong thread");
  u8*pm=lua_newuserdatauv(L,sz+32,0); int own=lua_gettop(L); memset(pm,0,sz+32); int a=first; u8*ret=0;
  for(u8*p=PTR(f,G.cprops);p;p=PTR(p,G.ffnext)){u64 fl=pflags(p); if(!(fl&CPF_PARM))continue; if(fl&CPF_RET){ret=p;continue;}
    int k=kind(p),out=(fl&CPF_OUT)&&!(fl&CPF_CONST);
    if(a<=top&&!lua_isnil(L,a)){ int fill=!(out&&lua_istable(L,a)&&!lua_next(L,(lua_pushnil(L),a))); if(fill&&out&&lua_istable(L,a))lua_pop(L,2);
      if(fill&&!(out&&lua_istable(L,a)&&k!=K_STRUCT&&k!=K_ARRAY)) set_val(L,p,pm+RD(int,p,G.poff),a); }
    a++; }
  lua_settop(L,own); lua_State*was=G.L; G.L=L; dispatch(o,f,pm); G.L=was;
  a=first; char b[256];
  for(u8*p=PTR(f,G.cprops);p;p=PTR(p,G.ffnext)){u64 fl=pflags(p); if(!(fl&CPF_PARM)||(fl&CPF_RET))continue; int k=kind(p); u8*at=pm+RD(int,p,G.poff);
    if((fl&CPF_OUT)&&!(fl&CPF_CONST)&&a<=top){ US*u;
      if(lua_istable(L,a)){
        if(k==K_STRUCT){for(u8*st=PTR(p,G.sub);st;st=super_of(st))for(u8*q=PTR(st,G.cprops);q;q=PTR(q,G.ffnext)){prop_name(q,b,sizeof b);push_val(L,q,at+RD(int,q,G.poff),own);lua_setfield(L,a,b);}}
        else if(k==K_ARRAY){u8*in=inner(p);int es=RD(int,in,G.esz),n=RD(int,at,8);for(int i=0;i<n;i++){push_val(L,in,PTR(at,0)+(size_t)i*es,own);lua_rawseti(L,a,i+1);}}
        else {prop_name(p,b,sizeof b);push_val(L,p,at,own);lua_setfield(L,a,b);} }
      else if(k==K_STRUCT&&(u=luaL_testudata(L,a,MS)))memcpy(u->p,at,RD(int,PTR(p,G.sub),G.size));
    } else if(k==K_STR&&a<=top)eng_free(PTR(at,0));
    if(k==K_ARRAY){int e=kind(inner(p)); if(e!=K_STRUCT&&e!=K_ARRAY&&e!=K_MAP&&e!=K_SET&&e!=K_RAW&&e!=K_MULTI&&e!=K_DELE&&e!=K_STR&&e!=K_TEXT&&e!=K_SOFT&&e!=K_BAD){eng_free(PTR(at,0));PTR(at,0)=0;RD(u64,at,8)=0;}}   /* its values are copied by now; the caller owns the list */
    a++; }
  if(!ret)return 0; push_val(L,ret,pm+RD(int,ret,G.poff),own); if(kind(ret)==K_STR)eng_free(PTR(pm,RD(int,ret,G.poff))); return 1;
}

/* ---------- UObject ---------- */
static u8*lookup(lua_State*L,u8*cls,int key,int*isfn){       /* class -> name -> property or function */
  luaL_getsubtable(L,LUA_REGISTRYINDEX,"mh.cache"); lua_pushfstring(L,"%p/%d/%d",cls,O_INDEX(cls),(int)RD(u32,O_NAME(cls),0)); lua_pushvalue(L,-1);
  if(lua_rawget(L,-3)!=LUA_TTABLE){lua_pop(L,1);lua_newtable(L);lua_pushvalue(L,-1);lua_insert(L,-3);lua_rawset(L,-4);}else lua_remove(L,-2);
  lua_pushvalue(L,key); int t=lua_rawget(L,-2); u8*r=0; *isfn=0;
  if(t==LUA_TNIL){ const char*n=lua_tostring(L,key); r=find_prop(cls,n); if(!r){r=find_func(cls,n);*isfn=r!=0;} lua_pushvalue(L,key); lua_pushinteger(L,(lua_Integer)(u64)r<<1|*isfn); lua_rawset(L,-4);}
  else {lua_Integer x=lua_tointeger(L,-1);*isfn=x&1;r=(u8*)((u64)x>>1);}
  lua_pop(L,3); return r;
}
static int o_index(lua_State*L){
  UO*u=luaL_checkudata(L,1,MO); luaL_getmetafield(L,1,"m"); lua_pushvalue(L,2); if(lua_rawget(L,-2)!=LUA_TNIL)return 1; lua_pop(L,2);
  if(!u->p||lua_type(L,2)!=LUA_TSTRING){push_obj(L,0);return 1;} chk(L,1); int fn; u8*r=lookup(L,O_CLASS(u->p),2,&fn);
  if(!r&&(cls_named(u->p,"Class")||cls_named(u->p,"BlueprintGeneratedClass"))){r=find_func(u->p,lua_tostring(L,2));fn=1;}
  if(!r)push_obj(L,0); else if(fn)push_obj(L,r); else push_val(L,r,u->p+RD(int,r,G.poff),1); return 1;
}
static int o_newindex(lua_State*L){
  u8*o=chk(L,1); luaL_checkstring(L,2); int fn; u8*r=lookup(L,O_CLASS(o),2,&fn); if(!r||fn)return luaL_error(L,"no property called %s",lua_tostring(L,2)); set_val(L,r,o+RD(int,r,G.poff),3); return 0;
}
static int o_call(lua_State*L){
  u8*f=chk(L,1); if(!cls_named(f,"Function")&&!cls_named(f,"DelegateFunction"))return luaL_error(L,"tried to call something that isn't a function"); u8*o=chk(L,2);
  if(!child_of(O_CLASS(o),O_OUTER(f))){ if(child_of(o,O_OUTER(f))&&G.cdo&&PTR(o,G.cdo))o=PTR(o,G.cdo); else return luaL_error(L,"that object doesn't have this function"); }
  return call_fn(L,o,f,3);
}
static int o_eq(lua_State*L){UO*a=luaL_testudata(L,1,MO),*b=luaL_testudata(L,2,MO);lua_pushboolean(L,a&&b&&a->p==b->p&&(!a->p||a->i==b->i));return 1;}
static int o_valid(lua_State*L){UO*u=luaL_checkudata(L,1,MO);lua_pushboolean(L,alive(u->p,u->i));return 1;}
static int o_path(lua_State*L){char b[2048];u8*o=chk(L,1);path_of(o,b,sizeof b);lua_pushstring(L,b);return 1;}
static int o_full(lua_State*L){char b[2304];UO*u=luaL_checkudata(L,1,MO);if(!alive(u->p,u->i)){lua_pushnil(L);return 1;}int k=name_text(O_NAME(O_CLASS(u->p)),b,256);b[k++]=' ';path_of(u->p,b+k,2048);lua_pushstring(L,b);return 1;}
static int o_fname(lua_State*L){push_name(L,O_NAME(chk(L,1)));return 1;}
static int o_class(lua_State*L){push_obj(L,O_CLASS(chk(L,1)));return 1;}
static int o_outer(lua_State*L){push_obj(L,O_OUTER(chk(L,1)));return 1;}
static int o_addr(lua_State*L){UO*u=luaL_checkudata(L,1,MO);lua_pushinteger(L,(lua_Integer)(u64)u->p);return 1;}
static int o_isa(lua_State*L){u8*o=chk(L,1),*c=0; if(lua_type(L,2)==LUA_TSTRING){lua_getglobal(L,"StaticFindObject");lua_pushvalue(L,2);lua_call(L,1,1);UO*u=luaL_testudata(L,-1,MO);if(u)c=u->p;}else{UO*u=luaL_checkudata(L,2,MO);c=u->p;}lua_pushboolean(L,c&&child_of(O_CLASS(o),c));return 1;}
static int o_flags(lua_State*L){u8*o=chk(L,1);int w=lua_tointeger(L,lua_upvalueindex(1));u32 m=(u32)luaL_checkinteger(L,2),f=w<2?O_FLAGS(o):RD(u32,item(O_INDEX(o)),IFL);lua_pushboolean(L,w==0?(f&m)==m:(f&m)!=0);return 1;}
static int o_super(lua_State*L){push_obj(L,super_of(chk(L,1)));return 1;}
static int o_cdo(lua_State*L){u8*c=chk(L,1);push_obj(L,PTR(c,G.cdo));return 1;}
static int o_iscls(lua_State*L){u8*o=chk(L,1);char b[128];name_text(O_NAME(O_CLASS(o)),b,sizeof b);size_t n=strlen(b);lua_pushboolean(L,n>=5&&!strcmp(b+n-5,"Class"));return 1;}
static int o_eachp(lua_State*L){u8*c=chk(L,1);for(u8*p=PTR(c,G.cprops);p;p=PTR(p,G.ffnext)){lua_pushvalue(L,2);push_two(L,MP,p,0,1);lua_call(L,1,1);int s=lua_toboolean(L,-1);lua_pop(L,1);if(s)break;}return 0;}
static int o_eachf(lua_State*L){u8*c=chk(L,1);for(u8*f=PTR(c,G.children);f;f=PTR(f,G.fnext)){lua_pushvalue(L,2);push_obj(L,f);lua_call(L,1,1);int s=lua_toboolean(L,-1);lua_pop(L,1);if(s)break;}return 0;}
static int o_getprop(lua_State*L){u8*o=chk(L,1);u8*p=find_prop(cls_named(o,"ScriptStruct")||cls_named(o,"Function")?o:O_CLASS(o),luaL_checkstring(L,2));if(!p)push_obj(L,0);else push_two(L,MP,p,0,1);return 1;}
static int o_type(lua_State*L){UO*u=luaL_checkudata(L,1,MO);const char*t="UObject";if(alive(u->p,u->i)){if(cls_named(u->p,"Function"))t="UFunction";else if(cls_named(u->p,"Class")||cls_named(u->p,"BlueprintGeneratedClass"))t="UClass";else if(cls_named(u->p,"ScriptStruct"))t="UScriptStruct";else if(cls_named(u->p,"Enum")||cls_named(u->p,"UserDefinedEnum"))t="UEnum";else{for(u8*c=O_CLASS(u->p);c;c=super_of(c))if(is_named(c,"Actor")){t="AActor";break;}}}lua_pushstring(L,t);return 1;}
/* ---------- struct / list / map / param / property / name / text ---------- */
static int s_index(lua_State*L){
  US*u=chk2(L,1,MS); luaL_getmetafield(L,1,"m");lua_pushvalue(L,2);if(lua_rawget(L,-2)!=LUA_TNIL)return 1; lua_settop(L,2); int fn; u8*r=lua_type(L,2)==LUA_TSTRING?lookup(L,u->t,2,&fn):0;
  if(!r||fn){push_obj(L,0);return 1;} push_val(L,r,u->p+RD(int,r,G.poff),1); return 1;
}
static int s_newindex(lua_State*L){US*u=chk2(L,1,MS);int fn;luaL_checkstring(L,2);u8*r=lookup(L,u->t,2,&fn);if(!r||fn)return luaL_error(L,"no field called %s",lua_tostring(L,2));set_val(L,r,u->p+RD(int,r,G.poff),3);return 0;}
static int s_valid(lua_State*L){lua_pushboolean(L,((US*)lua_touserdata(L,1))->p!=0);return 1;}
static int s_addr(lua_State*L){lua_pushinteger(L,(lua_Integer)(u64)((US*)lua_touserdata(L,1))->p);return 1;}
static int s_struct(lua_State*L){push_obj(L,chk2(L,1,MS)->t);return 1;}
static int a_len(lua_State*L){lua_pushinteger(L,RD(int,chk2(L,1,MA)->p,8));return 1;}
static int a_max(lua_State*L){lua_pushinteger(L,RD(int,chk2(L,1,MA)->p,12));return 1;}
static int a_index(lua_State*L){US*u=chk2(L,1,MA); if(!lua_isinteger(L,2)&&!lua_isnumber(L,2)){luaL_getmetafield(L,1,"m");lua_pushvalue(L,2);lua_rawget(L,-2);return 1;} lua_Integer i=(lua_Integer)lua_tonumber(L,2); if(i<1||i>RD(int,u->p,8))return luaL_error(L,"list has no item %d",(int)i); u8*in=inner(u->t);push_val(L,in,PTR(u->p,0)+(i-1)*RD(int,in,G.esz),1);return 1;}
static int a_newindex(lua_State*L){US*u=chk2(L,1,MA);lua_Integer i=luaL_checkinteger(L,2);int n=RD(int,u->p,8);if(i<1||i>(lua_Integer)n+1)return luaL_error(L,"list has no item %d",(int)i);u8*in=inner(u->t);int es=RD(int,in,G.esz);if(i==n+1){arr_grow(L,u->p,es,n+1);memset(PTR(u->p,0)+(size_t)n*es,0,es);RD(int,u->p,8)=n+1;}set_val(L,in,PTR(u->p,0)+(i-1)*es,3);return 0;}
static int a_add(lua_State*L){lua_settop(L,2);US*u=chk2(L,1,MA);lua_pushinteger(L,(lua_Integer)RD(int,u->p,8)+1);lua_insert(L,2);return a_newindex(L);}
static int a_empty(lua_State*L){RD(int,chk2(L,1,MA)->p,8)=0;return 0;}
static int a_each(lua_State*L){US*u=chk2(L,1,MA);u8*in=inner(u->t);int es=RD(int,in,G.esz);for(int i=0;i<RD(int,chk2(L,1,MA)->p,8);i++){lua_pushvalue(L,2);lua_pushinteger(L,i+1);push_two(L,MV,PTR(u->p,0)+(size_t)i*es,in,1);lua_call(L,2,1);int s=lua_toboolean(L,-1);lua_pop(L,1);if(s)break;}return 0;}
typedef struct{u8*k,*v;int vo,sz;}ML;
static int map_lay(u8*p,ML*m){int set=kind(p)==K_SET;m->k=PTR(p,G.sub);m->v=set?0:PTR(p,G.sub+8);int*l=(int*)(p+G.sub+(set?8:16));m->vo=set?0:l[0];m->sz=set?l[2]:l[3];int need=m->vo+RD(int,set?m->k:m->v,G.esz);return is_prop(m->k)&&(set||is_prop(m->v))&&m->sz>=need&&m->sz<=need+64;}
static u32*map_bits(u8*a){u32*h=RD(u32*,a,0x20);return h?h:(u32*)(a+0x10);}
static int m_len(lua_State*L){u8*a=chk2(L,1,MM)->p;lua_pushinteger(L,RD(int,a,8)-RD(int,a,0x34));return 1;}
static int m_each(lua_State*L){US*u=chk2(L,1,MM);ML m;if(!map_lay(u->t,&m))return luaL_error(L,"this map's layout isn't supported");for(int i=0;i<RD(int,chk2(L,1,MM)->p,8);i++){if(!(map_bits(u->p)[i>>5]>>(i&31)&1))continue;u8*e=PTR(u->p,0)+(size_t)i*m.sz;lua_pushvalue(L,2);push_two(L,MV,e,m.k,1);if(m.v)push_two(L,MV,e+m.vo,m.v,1);lua_call(L,m.v?2:1,1);int s=lua_toboolean(L,-1);lua_pop(L,1);if(s)break;}return 0;}
static int m_at(lua_State*L,US*u,ML*m){   /* where the key at 2 is, or -1 */
  if(!map_lay(u->t,m))return luaL_error(L,"this map's layout isn't supported"); int top=lua_gettop(L),es=RD(int,m->k,G.esz),k=kind(m->k); u8 key[64]={0}; if(es>64||k==K_TEXT||k==K_STRUCT)return luaL_error(L,"keys of this kind can't be looked up"); if(k==K_STR){lua_getglobal(L,"tostring");lua_pushvalue(L,2);lua_call(L,1,1);}else set_val(L,m->k,key,2);
  for(int i=0;i<RD(int,u->p,8);i++){if(!(map_bits(u->p)[i>>5]>>(i&31)&1))continue;u8*e=PTR(u->p,0)+(size_t)i*m->sz;int same;if(k==K_STR){push_str16(L,e);same=lua_rawequal(L,-1,-2);lua_pop(L,1);}else same=!memcmp(e,key,es);if(same){lua_settop(L,top);return i;}} lua_settop(L,top); return -1;}
static int m_find(lua_State*L){US*u=chk2(L,1,MM);ML m;int i=m_at(L,u,&m);if(i<0){lua_pushnil(L);return 1;}if(m.v)push_two(L,MV,PTR(u->p,0)+(size_t)i*m.sz+m.vo,m.v,1);else lua_pushboolean(L,1);return 1;}
static int m_has(lua_State*L){US*u=chk2(L,1,MM);ML m;lua_pushboolean(L,m_at(L,u,&m)>=0);return 1;}
/* The game finds a key through its hash, and how it makes one differs per kind and version. A table with a single bucket needs none:
 * every entry hangs on one chain. The game makes its own buckets again the next time it adds something */
static void m_chain(u8*a,const ML*m,int set,u8*t){ int nx=((int*)(t+G.sub+(set?8:16)))[set?0:1],hx=((int*)(t+G.sub+(set?8:16)))[set?1:2],head=-1; for(int i=0;i<RD(int,a,8);i++)if(map_bits(a)[i>>5]>>(i&31)&1){u8*e=PTR(a,0)+(size_t)i*m->sz;RD(int,e,nx)=head;RD(int,e,hx)=0;head=i;} int*h=RD(int*,a,0x40); if(!h)h=(int*)(a+0x38); h[0]=head; RD(int,a,0x48)=1; }
static int m_add(lua_State*L){ US*u=chk2(L,1,MM); ML m; u8*a=u->p; int i=m_at(L,u,&m),set=!m.v; if(i>=0){if(m.v)set_val(L,m.v,PTR(a,0)+(size_t)i*m.sz+m.vo,3);return 0;}
  u8*tmp=lua_newuserdatauv(L,m.sz+16,0); memset(tmp,0,m.sz+16); set_val(L,m.k,tmp,2); if(m.v)set_val(L,m.v,tmp+m.vo,3);      /* a wrong value stops here, before the map is touched */
  int nf=RD(int,a,0x34); if(nf>0){i=RD(int,a,0x30);int nx=RD(int,PTR(a,0)+(size_t)i*m.sz,4);RD(int,a,0x30)=nx;if(--nf>0&&nx>=0)RD(int,PTR(a,0)+(size_t)nx*m.sz,0)=-1;RD(int,a,0x34)=nf;}
  else { i=RD(int,a,8); int mx=RD(int,a,0x2c); if(mx<128&&!RD(u32*,a,0x20))mx=128; if(i>=mx){int nm=mx*2;u32*b=eng_alloc(nm/8);if(!b)return luaL_error(L,"the game had no memory for this map");memset(b,0,nm/8);memcpy(b,map_bits(a),mx/8);if(RD(u32*,a,0x20))eng_free(RD(u32*,a,0x20));RD(u32*,a,0x20)=b;mx=nm;} arr_grow(L,a,m.sz,i+1); RD(int,a,0x2c)=mx; RD(int,a,8)=i+1; RD(int,a,0x28)=i+1; }
  memcpy(PTR(a,0)+(size_t)i*m.sz,tmp,m.sz); map_bits(a)[i>>5]|=1u<<(i&31); m_chain(a,&m,set,u->t); return 0; }
static int m_del(lua_State*L){ US*u=chk2(L,1,MM); ML m; u8*a=u->p; int i=m_at(L,u,&m); if(i<0)return 0; u8*e=PTR(a,0)+(size_t)i*m.sz; map_bits(a)[i>>5]&=~(1u<<(i&31)); int nf=RD(int,a,0x34),ff=RD(int,a,0x30); RD(int,e,0)=-1; RD(int,e,4)=nf>0?ff:-1; if(nf>0)RD(int,PTR(a,0)+(size_t)ff*m.sz,0)=i; RD(int,a,0x30)=i; RD(int,a,0x34)=nf+1; m_chain(a,&m,!m.v,u->t); return 0; }
static int m_empty(lua_State*L){ US*u=chk2(L,1,MM); ML m; u8*a=u->p; if(!map_lay(u->t,&m))return luaL_error(L,"this map's layout isn't supported"); for(int i=0;i<RD(int,a,8);i++)map_bits(a)[i>>5]&=~(1u<<(i&31)); RD(int,a,8)=0;RD(int,a,0x28)=0;RD(int,a,0x30)=-1;RD(int,a,0x34)=0; m_chain(a,&m,!m.v,u->t); return 0; }
/* what the game calls when something happens: pairs of an object and the name of its function. One pair, or a list of them */
static int d_list(US*u,u8**l){int one=kind(u->t)==K_DELE;*l=one?u->p:PTR(u->p,0);return one?weak(u->p)!=0:RD(int,u->p,8);}
static int d_get(lua_State*L){US*u=chk2(L,1,MD);u8*l;int n=d_list(u,&l),k=0;if(!n){lua_pushnil(L);return 1;}lua_newtable(L);for(int i=0;i<n;i++){u8*o=weak(l+i*16);if(!o)continue;lua_newtable(L);push_obj(L,o);lua_setfield(L,-2,"Object");push_name(L,l+i*16+8);lua_setfield(L,-2,"FunctionName");lua_rawseti(L,-2,++k);}return 1;}
static void d_pair(lua_State*L,u8*o16){u8*o=chk(L,2);memset(o16,0,16);RD(int,o16,0)=O_INDEX(o);RD(int,o16,4)=RD(int,item(O_INDEX(o)),0x10);if(!RD(int,o16,4))luaL_error(L,"that object can't be bound yet");void*n=luaL_testudata(L,3,MN);if(n)memcpy(o16+8,n,8);else{size_t z;const char*s=luaL_checklstring(L,3,&z);name_make(s,z,o16+8);}char b[256];name_text(o16+8,b,sizeof b);if(!find_func(O_CLASS(o),b))luaL_error(L,"that object has no function %s",b);}
static int d_add(lua_State*L){US*u=chk2(L,1,MD);u8 p[16],*l;d_pair(L,p);int n=d_list(u,&l);if(kind(u->t)==K_DELE){memcpy(u->p,p,16);return 0;}for(int i=0;i<n;i++)if(!memcmp(l+i*16,p,16))return 0;arr_grow(L,u->p,16,n+1);memcpy(PTR(u->p,0)+(size_t)n*16,p,16);RD(int,u->p,8)=n+1;return 0;}
static int d_del(lua_State*L){US*u=chk2(L,1,MD);u8 p[16],*l;d_pair(L,p);int n=d_list(u,&l);for(int i=0;i<n;i++)if(!memcmp(l+i*16,p,16)){if(kind(u->t)==K_DELE){memset(l,0,16);return 0;}memmove(l+i*16,l+(i+1)*16,(size_t)(n-1-i)*16);RD(int,u->p,8)=n-1;return 0;}return 0;}
static int d_clear(lua_State*L){US*u=chk2(L,1,MD);if(kind(u->t)==K_DELE)memset(u->p,0,16);else RD(int,u->p,8)=0;return 0;}
static int o_ff(lua_State*L){u8*o=chk(L,1);if(!cls_named(o,"Function")||!G.f.fflags){lua_pushinteger(L,0);return 1;}if(lua_isinteger(L,2)){RD(u32,o,G.f.fflags)=(u32)lua_tointeger(L,2);return 0;}lua_pushinteger(L,RD(u32,o,G.f.fflags));return 1;}
static int v_get(lua_State*L){US*u=luaL_checkudata(L,1,MV);if(!u->p){lua_pushnil(L);return 1;}chk_owner(L,1);push_val(L,u->t,u->p,1);return 1;}
static int v_set(lua_State*L){US*u=chk2(L,1,MV);if(!u->p)return luaL_error(L,"this value isn't available here");set_val(L,u->t,u->p,2);return 0;}
static int v_type(lua_State*L){lua_pushliteral(L,MV);return 1;}
/* names and values of an enum: a list of {name, number} pairs right after its text name. The place is checked before it is believed */
static int o_enum(lua_State*L){u8*o=chk(L,1);if(!cls_named(o,"Enum")&&!cls_named(o,"UserDefinedEnum"))return luaL_error(L,"this isn't an enum");static const int at[]={0x40,0x38,0x48,0x30,0x50,0x58};
  for(int a=0;a<6;a++){if(!ok(o+at[a],16))continue;u8*d=PTR(o,at[a]);int n=RD(int,o,at[a]+8),c=RD(int,o,at[a]+12);if(n<1||n>70000||c<n||c>200000||!ok(d,(size_t)n*16))continue;int good=1;char b[600];for(int i=0;i<n&&i<12&&good;i++){long long v=RD(long long,d,i*16+8);good=name_text(d+i*16,b,sizeof b)>0&&strcmp(b,"None")&&v>-(1ll<<40)&&v<(1ll<<62);}if(!good)continue;
    lua_createtable(L,n,0);for(int i=0;i<n;i++){lua_createtable(L,2,0);push_name(L,d+i*16);lua_rawseti(L,-2,1);lua_pushinteger(L,RD(long long,d,i*16+8));lua_rawseti(L,-2,2);lua_rawseti(L,-2,i+1);}return 1;}
  return luaL_error(L,"this game keeps its enums differently");}
/* the rows of a data table: a map of name -> row, right behind the pointer to what a row looks like */
static int o_rows(lua_State*L){u8*o=chk(L,1);u8*p=find_prop(O_CLASS(o),"RowStruct");if(!p)return luaL_error(L,"this isn't a data table");int at=RD(int,p,G.poff);u8*st=PTR(o,at),*m=o+at+8;const char*only=luaL_optstring(L,2,0);if(!ok(st,0x40)||!ok(m,0x50))return luaL_error(L,"this data table isn't ready");
  int n=RD(int,m,8),c=RD(int,m,12);u8*d=PTR(m,0);if(n<0||c<n||n>2000000||(n&&(!ok(d,(size_t)n*24)||!ok(map_bits(m),(size_t)(n+31)/32*4))))return luaL_error(L,"this game keeps its data tables differently");if(!only)lua_newtable(L);
  for(int i=0,k=0;i<n;i++){if(!(map_bits(m)[i>>5]>>(i&31)&1))continue;u8*e=d+(size_t)i*24;u8*r=PTR(e,8);char b[600];int z=name_text(e,b,sizeof b);if(!ok(r,1))continue;if(only){if(strcasecmp(b,only))continue;push_two(L,MS,r,st,1);return 1;}lua_createtable(L,2,0);lua_pushlstring(L,b,z);lua_rawseti(L,-2,1);push_two(L,MS,r,st,1);lua_rawseti(L,-2,2);lua_rawseti(L,-2,++k);}
  if(only)lua_pushnil(L);return 1;}
static int p_mask(lua_State*L){u8*p=((US*)luaL_checkudata(L,1,MP))->p;lua_pushinteger(L,kind(p)==K_BOOL?p[G.sub+lua_tointeger(L,lua_upvalueindex(1))]:0);return 1;}
static int p_ptr(lua_State*L){u8*p=((US*)luaL_checkudata(L,1,MP))->p;u8*b=0;if(lua_isinteger(L,2))b=(u8*)(u64)lua_tointeger(L,2);else if(luaL_testudata(L,2,MS))b=chk2(L,2,MS)->p;else b=chk(L,2);lua_pushinteger(L,(lua_Integer)(u64)(b+RD(int,p,G.poff)+luaL_optinteger(L,3,0)*RD(int,p,G.esz)));return 1;}
static int p_name(lua_State*L){push_name(L,((US*)luaL_checkudata(L,1,MP))->p+G.ffname);return 1;}
static int p_cls(lua_State*L){char b[128];lua_pushstring(L,prop_type(((US*)luaL_checkudata(L,1,MP))->p,b,sizeof b));return 1;}
static int p_num(lua_State*L){lua_pushinteger(L,RD(int,((US*)luaL_checkudata(L,1,MP))->p,lua_tointeger(L,lua_upvalueindex(1))?G.esz:G.poff));return 1;}
static int p_sub(lua_State*L){u8*p=((US*)luaL_checkudata(L,1,MP))->p;int k=kind(p);if(k==K_ARRAY){push_two(L,MP,inner(p),0,1);}else if(k==K_STRUCT||k==K_OBJ||k==K_WEAK||k==K_SOFT||k==K_IFACE)push_obj(L,PTR(p,G.sub));else push_obj(L,0);return 1;}
static int p_enum(lua_State*L){u8*p=((US*)luaL_checkudata(L,1,MP))->p;int k=kind(p);u8*e=k==K_ENUM?PTR(p,G.sub+8):k==K_U8?PTR(p,G.sub):0;push_obj(L,e);return 1;}
static int n_str(lua_State*L){char b[1200];int n=name_text(luaL_checkudata(L,1,MN),b,sizeof b);lua_pushlstring(L,b,n);return 1;}
static int n_eq(lua_State*L){void*a=luaL_testudata(L,1,MN),*b=luaL_testudata(L,2,MN);lua_pushboolean(L,a&&b&&!memcmp(a,b,8));return 1;}
static int n_idx(lua_State*L){lua_pushinteger(L,RD(u32,luaL_checkudata(L,1,MN),0));return 1;}
static int l_fname(lua_State*L){u8 n[8];if(lua_isinteger(L,1)){memset(n,0,8);RD(u32,n,0)=(u32)lua_tointeger(L,1);}else{size_t k;const char*s=luaL_tolstring(L,1,&k);name_make(s,k,n);}push_name(L,n);return 1;}
static int l_ftext(lua_State*L){if(luaL_testudata(L,1,MT)){lua_settop(L,1);return 1;}if(!Lb.totext)return luaL_error(L,"text isn't available in this game");lua_settop(L,1);luaL_tolstring(L,1,0);return call_fn(L,Lb.txlib,Lb.totext,2);}
static int t_str(lua_State*L){luaL_checkudata(L,1,MT);if(!Lb.fromtext)return luaL_error(L,"text isn't available in this game");call_fn(L,Lb.txlib,Lb.fromtext,1);luaL_tolstring(L,-1,0);return 1;}
static int r_get(lua_State*L){URAW*r=luaL_checkudata(L,1,MR);push_obj(L,r->k==K_SOFT?weak(r->b):0);return 1;}

/* ---------- searching ---------- */
static int l_find(lua_State*L){
  int a=lua_gettop(L); const char*s=0; for(int i=1;i<=a&&!s;i++)if(lua_type(L,i)==LUA_TSTRING)s=lua_tostring(L,i); if(!s)return luaL_error(L,"expected an object path");
  luaL_getsubtable(L,LUA_REGISTRYINDEX,"mh.paths"); if(lua_getfield(L,-1,s)==LUA_TUSERDATA){UO*u=lua_touserdata(L,-1);if(alive(u->p,u->i))return 1;} lua_pop(L,1);
  u8*o=find_path(s,0); push_obj(L,o); if(o){lua_pushvalue(L,-1);lua_setfield(L,-3,s);} return 1;
}
static int l_findof(lua_State*L){              /* FindFirstOf / FindAllOf by short class name, subclasses included */
  size_t n;const char*s=luaL_checklstring(L,1,&n);int all=lua_tointeger(L,lua_upvalueindex(1)),c=0;u8 id[8];name_make(s,n,id);if(!RD(u32,id,0)){if(all)lua_pushnil(L);else push_obj(L,0);return 1;}
  struct{u8*c;int y;}memo[1024]; memset(memo,0,sizeof memo); if(all)lua_newtable(L);
  for(int i=0,m=nobj();i<m;i++){u8*o=obj_at(i);if(!o||(O_FLAGS(o)&0x30)||(RD(u32,item(i),IFL)&DEADFLAGS))continue;u8*k=O_CLASS(o);u32 h=((u64)k>>4)&1023;if(memo[h].c!=k){memo[h].c=k;memo[h].y=0;for(u8*q=k;q;q=super_of(q))if(!memcmp(O_NAME(q),id,8)){memo[h].y=1;break;}}
    if(memo[h].y){push_obj(L,o);if(!all)return 1;lua_rawseti(L,-2,++c);}}
  if(!all)push_obj(L,0);else if(!c)lua_pushnil(L); return 1;
}
static int l_each(lua_State*L){for(int i=0,m=nobj();i<m;i++){u8*o=obj_at(i);if(!o)continue;lua_pushvalue(L,1);push_obj(L,o);lua_pushinteger(L,i>>16);lua_pushinteger(L,i&0xFFFF);lua_call(L,3,1);int s=lua_toboolean(L,-1);lua_pop(L,1);if(s)break;}return 0;}
static int l_invalid(lua_State*L){push_obj(L,0);return 1;}

/* ---------- running scripts safely ---------- */
static void guard(lua_State*L,lua_Debug*d){(void)d;if(plat_now()>G.limit)luaL_error(L,"stopped: this script held the game up for too long");}
static int trace(lua_State*L){luaL_tolstring(L,1,0);luaL_traceback(L,L,lua_tostring(L,-1),1);return 1;}
static int run(lua_State*L,int na,int nr,double budget){
  int at=lua_gettop(L)-na; lua_pushcfunction(L,trace);lua_insert(L,at); double old=G.limit; if(!G.busy++)G.limit=plat_now()+budget;
  int r=lua_pcall(L,na,nr,at); if(!--G.busy)G.limit=old; lua_remove(L,at); if(r){static int errs; if(errs++<400)eng_log("script error: %s",lua_tostring(L,-1)); lua_pop(L,1);} return r;
}
/* ---------- RegisterHook: swap the function pointer held in the game's own function object ---------- */
typedef void (*nat_t)(void*,void*,void*);
extern char hook_thunks[],slot_thunks[];
static struct{u8*f;int i;nat_t orig;}hk[512]; static int nhk;
__attribute__((used)) void hook_entry(void*ctx,u8*fr,void*res,u32 n){
  u8*f=hk[n].f; nat_t go=hk[n].orig; if(pthread_self()!=G.tid||!G.L||G.busy>8){go(ctx,fr,res);return;}
  /* the frame belongs to this function when the engine called it; then its values can be read */
  u8*vals=PTR(fr,0x10)==f?PTR(fr,0x28):0; lua_State*L=G.L; static int warned[512];
  if(!vals&&F_PSIZE(f)&&!warned[n]){char b[1024];warned[n]=1;path_of(f,b,sizeof b);eng_log("note: %s was called from inside a Blueprint; its values can't be read there",b);}
  for(int post=0;post<2;post++){
    int top=lua_gettop(L); if(!lua_checkstack(L,40)){if(!post)go(ctx,fr,res);continue;}
    lua_getfield(L,LUA_REGISTRYINDEX,"mh.onhook"); lua_pushinteger(L,n);lua_pushboolean(L,post);push_obj(L,ctx); int na=3; u8*ret=0;
    for(u8*p=PTR(f,G.cprops);p&&na<34;p=PTR(p,G.ffnext)){u64 fl=pflags(p);if(!(fl&CPF_PARM))continue;if(fl&CPF_RET){ret=p;continue;}push_two(L,MV,vals?vals+RD(int,p,G.poff):0,p,0);na++;}
    if(post&&ret&&res){push_two(L,MV,res,ret,0);na++;}
    run(L,na,0,2.0); lua_settop(L,top); if(!post)go(ctx,fr,res);
  }
}
static int l_hook(lua_State*L){                /* returns the hook's slot; Lua keeps the callbacks */
  u8*f=chk(L,1);if(!cls_named(f,"Function"))return luaL_error(L,"that isn't a function"); for(int i=0;i<nhk;i++)if(hk[i].f==f&&hk[i].i==O_INDEX(f)&&PTR(f,G.f.func)==(u8*)(hook_thunks+i*16)){lua_pushinteger(L,i);return 1;}
  /* Blueprint events can jump straight into their event graph, past the pointer hooked here. Without the
     shortcut the event's own code runs and makes the same jump itself. */
  if(!(RD(u32,f,G.f.fflags)&0x400)){u8*g=PTR(f,G.f.func-0x10);char b[256];int was=G.safe;G.safe=1;if(g&&!((u64)g&7)&&ok(g,0x28)&&cls_named(g,"Function")&&name_text(O_NAME(g),b,sizeof b)&&!strncmp(b,"ExecuteUbergraph",16))PTR(f,G.f.func-0x10)=0;G.safe=was;}
  if(nhk==512)return luaL_error(L,"too many hooks"); int n=nhk++;hk[n].f=f;hk[n].i=O_INDEX(f);hk[n].orig=(nat_t)PTR(f,G.f.func); __atomic_store_n((void**)(f+G.f.func),(void*)(hook_thunks+n*16),__ATOMIC_RELEASE); lua_pushinteger(L,n);return 1;
}
/* ---------- new-object watch: a slice of the object list each frame ---------- */
static u8**snap;static int snapn,snapat; static int watch;
static void look_new(lua_State*L){
  int n=nobj(); if(n>snapn){int c=n+65536;u8**m=realloc(snap,(size_t)c*8);if(!m)return;memset(m+snapn,0,(size_t)(c-snapn)*8);
    int fresh=!snap;snap=m;for(int i=0;fresh&&i<n;i++){u8*t=item(i);snap[i]=t?PTR(t,OAT):0;} snapn=c; if(fresh)return;}
  int todo=n/6+1; for(int k=0;k<todo;k++){ if(snapat>=n)snapat=0; int i=snapat++; u8*t=item(i);u8*o=t?PTR(t,OAT):0; if(o==snap[i])continue; snap[i]=o; if(!o||!watch||(O_FLAGS(o)&0x30)||!ok(O_CLASS(o),8))continue;
    if(O_FLAGS(o)&0x600){snap[i]=0;continue;}   /* still loading: look again next time round */
    lua_getfield(L,LUA_REGISTRYINDEX,"mh.onnew");push_obj(L,O_CLASS(o));push_obj(L,o);run(L,2,0,2.0);}
}
static int l_watch(lua_State*L){watch=lua_toboolean(L,1);return 0;}

/* ---------- files, kept inside this game's own folder ---------- */
static void relp(const char*in,char*o,int cap){
  char t[1024];snprintf(t,sizeof t,"%s",in);for(char*q=t;*q;q++)if(*q=='\\')*q='/'; char*s=t; for(char*q=t;*q;q++)if(!strncasecmp(q,"mods/",5)&&(q==t||q[-1]=='/'))s=q; int inmods=!strncasecmp(s,"mods/",5);
  if(!inmods){char*b=strrchr(s,'/');s=b?b+1:s;} int k=snprintf(o,cap,"%s",inmods?"Mods":"files");
  if(inmods)s+=5; char*sv,*st[64];int n=0; for(char*q=strtok_r(s,"/",&sv);q&&n<64;q=strtok_r(0,"/",&sv)){if(!strcmp(q,"."))continue;if(!strcmp(q,"..")){if(n)n--;continue;}st[n++]=q;} for(int i=0;i<n&&k<cap;i++)k+=snprintf(o+k,cap-k,"/%s",st[i]);
}
static int l_lifted(lua_State*L){int v=lua_toboolean(L,1);if(v!=eng_lifted)eng_log(v?"the game's own frame cap follows the limit now":"the game set its own frame cap again");eng_lifted=v;return 0;}
static int l_get(lua_State*L){char r[1100];size_t n;relp(luaL_checkstring(L,1),r,sizeof r);char*d=plat_get(r,&n);if(!d){lua_pushnil(L);return 1;}lua_pushlstring(L,d,n);free(d);return 1;}
static int l_put(lua_State*L){char r[1100];size_t n;relp(luaL_checkstring(L,1),r,sizeof r);const char*d=luaL_checklstring(L,2,&n);lua_pushboolean(L,!plat_put(r,d,n));return 1;}
static int l_remove(lua_State*L){char r[1100];relp(luaL_checkstring(L,1),r,sizeof r);return luaL_fileresult(L,!plat_remove(r),r);}
static int l_rename(lua_State*L){char a[1100],b[1100];relp(luaL_checkstring(L,1),a,sizeof a);relp(luaL_checkstring(L,2),b,sizeof b);return luaL_fileresult(L,!plat_rename(a,b),a);}
static int l_loadf(lua_State*L){char r[1100],c[1110];relp(luaL_checkstring(L,1),r,sizeof r);size_t z;char*own=plat_get(r,&z);if(!own){lua_pushnil(L);lua_pushfstring(L,"cannot open %s",r);return 2;}const char*s=own;if(z>3&&!memcmp(s,"\xEF\xBB\xBF",3)){s+=3;z-=3;}snprintf(c,sizeof c,"@%s",r);int bad=luaL_loadbufferx(L,s,z,c,"t");free(own);if(bad){lua_pushnil(L);lua_insert(L,-2);return 2;}return 1;}
static void ls_cb(void*u,const char*n,int d){lua_State*L=u;lua_newtable(L);lua_pushstring(L,n);lua_setfield(L,-2,"name");lua_pushboolean(L,d);lua_setfield(L,-2,"dir");lua_rawseti(L,-2,lua_rawlen(L,-2)+1);}
static int l_list(lua_State*L){char r[1100];relp(luaL_checkstring(L,1),r,sizeof r);lua_newtable(L);plat_list(r,ls_cb,L);return 1;}
static int l_log(lua_State*L){size_t n;const char*s=luaL_checklstring(L,1,&n);while(n&&(s[n-1]=='\n'||s[n-1]=='\r'))n--;eng_log("%.*s",(int)(n>4000?4000:n),s);return 0;}
int pe_net(int,void*,uint64_t);uint32_t pe_net_said(uint32_t);
static int l_net(lua_State*L){static uint32_t n;int on=lua_toboolean(L,1);int r=lua_isnoneornil(L,1)?0:pe_net(on,(void*)G.base,0x30000000);uint32_t a;while((a=pe_net_said(n))!=~0u){n++;eng_log("split screen: the game reached for something the second player doesn't have, at +%x",a);}lua_pushboolean(L,!r);return 1;}
static int l_now(lua_State*L){lua_pushnumber(L,plat_now()-G.t0);return 1;}
static int l_notify(lua_State*L){plat_notify(luaL_checkstring(L,1));return 0;}
static int l_pad(lua_State*L){eng_pad p={0,0};if(plat_pad(&p))return 0;lua_pushinteger(L,p.buttons);lua_pushboolean(L,p.touch);return 2;}

static void meta(lua_State*L,const char*n,const luaL_Reg*mm,const luaL_Reg*m){luaL_newmetatable(L,n);luaL_setfuncs(L,mm,0);lua_newtable(L);if(m)luaL_setfuncs(L,m,0);lua_pushvalue(L,-1);lua_setfield(L,-3,"m");if(lua_getfield(L,-2,"__index")==LUA_TNIL){lua_pop(L,1);lua_setfield(L,-2,"__index");lua_pop(L,1);}else lua_pop(L,3);}
static void u4_start(void);static int l_u4keys(lua_State*L),l_u4lua(lua_State*L),l_u4lib(lua_State*L);static void u4_frame(float dt);int u4_any(void),__attribute__((weak))pe_state(void);static int u4_n;
static int start_lua(void){
  lua_State*L=luaL_newstate(); if(!L)return -1; luaL_openlibs(L); lua_sethook(L,guard,LUA_MASKCOUNT,100000);
  meta(L,MO,(luaL_Reg[]){{"__index",o_index},{"__newindex",o_newindex},{"__call",o_call},{"__eq",o_eq},{0,0}},(luaL_Reg[]){{"IsValid",o_valid},{"GetFullName",o_full},{"GetPathName",o_path},{"GetFName",o_fname},{"GetClass",o_class},{"GetOuter",o_outer},{"GetAddress",o_addr},{"IsA",o_isa},{"GetSuperStruct",o_super},{"GetCDO",o_cdo},{"IsClass",o_iscls},{"IsAnyClass",o_iscls},{"ForEachProperty",o_eachp},{"ForEachFunction",o_eachf},{"GetProperty",o_getprop},{"mh_enum",o_enum},{"mh_rows",o_rows},{"mh_ff",o_ff},{"type",o_type},{0,0}});
  luaL_getmetatable(L,MO);lua_getfield(L,-1,"m");lua_pushinteger(L,0);lua_pushcclosure(L,o_flags,1);lua_setfield(L,-2,"HasAllFlags");lua_pushinteger(L,1);lua_pushcclosure(L,o_flags,1);lua_setfield(L,-2,"HasAnyFlags");lua_pushinteger(L,2);lua_pushcclosure(L,o_flags,1);lua_setfield(L,-2,"HasAnyInternalFlags");
  lua_pushcfunction(L,o_index);lua_setfield(L,-2,"GetPropertyValue");lua_pushcfunction(L,o_newindex);lua_setfield(L,-2,"SetPropertyValue");lua_setglobal(L,"__UObject");lua_pop(L,1);
  meta(L,MS,(luaL_Reg[]){{"__index",s_index},{"__newindex",s_newindex},{0,0}},(luaL_Reg[]){{"IsValid",s_valid},{"IsMappedToObject",s_valid},{"IsMappedToProperty",s_valid},{"GetStructAddress",s_addr},{"GetBaseAddress",s_addr},{"GetPropertyAddress",s_addr},{"GetStruct",s_struct},{0,0}});
  meta(L,MA,(luaL_Reg[]){{"__index",a_index},{"__newindex",a_newindex},{"__len",a_len},{0,0}},(luaL_Reg[]){{"GetArrayNum",a_len},{"GetArrayMax",a_max},{"GetArrayAddress",s_addr},{"GetArrayDataAddress",s_addr},{"ForEach",a_each},{"Empty",a_empty},{"Add",a_add},{"IsValid",s_valid},{0,0}});
  meta(L,MM,(luaL_Reg[]){{"__len",m_len},{0,0}},(luaL_Reg[]){{"ForEach",m_each},{"Find",m_find},{"Contains",m_has},{"Add",m_add},{"Remove",m_del},{"Empty",m_empty},{"IsValid",s_valid},{0,0}});
  meta(L,MD,(luaL_Reg[]){{0,0}},(luaL_Reg[]){{"Add",d_add},{"Remove",d_del},{"Clear",d_clear},{"GetBindings",d_get},{"IsValid",s_valid},{0,0}});luaL_getmetatable(L,MD);lua_getfield(L,-1,"m");lua_setglobal(L,"__Delegate");lua_pop(L,1);
  meta(L,MV,(luaL_Reg[]){{0,0}},(luaL_Reg[]){{"get",v_get},{"Get",v_get},{"set",v_set},{"Set",v_set},{"type",v_type},{0,0}});
  meta(L,MP,(luaL_Reg[]){{0,0}},(luaL_Reg[]){{"GetFName",p_name},{"GetType",p_cls},{"GetInner",p_sub},{"GetStruct",p_sub},{"GetPropertyClass",p_sub},{"GetInterfaceClass",p_sub},{"GetEnum",p_enum},{"ContainerPtrToValuePtr",p_ptr},{"IsValid",s_valid},{0,0}});
  luaL_getmetatable(L,MP);lua_getfield(L,-1,"m");lua_pushvalue(L,-1);lua_setglobal(L,"__Property");lua_pushinteger(L,0);lua_pushcclosure(L,p_num,1);lua_setfield(L,-2,"GetOffset_Internal");lua_pushinteger(L,1);lua_pushcclosure(L,p_num,1);lua_setfield(L,-2,"GetSize");static const char*const BM[]={"GetFieldSize","GetByteOffset","GetByteMask","GetFieldMask"};for(int i=0;i<4;i++){lua_pushinteger(L,i);lua_pushcclosure(L,p_mask,1);lua_setfield(L,-2,BM[i]);}lua_pop(L,2);
  meta(L,MN,(luaL_Reg[]){{"__tostring",n_str},{"__eq",n_eq},{0,0}},(luaL_Reg[]){{"ToString",n_str},{"GetComparisonIndex",n_idx},{"Equals",n_eq},{0,0}});
  meta(L,MT,(luaL_Reg[]){{"__tostring",t_str},{0,0}},(luaL_Reg[]){{"ToString",t_str},{0,0}});
  meta(L,MR,(luaL_Reg[]){{0,0}},(luaL_Reg[]){{"Get",r_get},{"get",r_get},{"GetWeakPtr",r_get},{0,0}});luaL_getmetatable(L,MR);lua_getfield(L,-1,"m");lua_setglobal(L,"__Raw");lua_pop(L,1);
  lua_settop(L,0);
  static const luaL_Reg g[]={{"StaticFindObject",l_find},{"ForEachUObject",l_each},{"CreateInvalidObject",l_invalid},{"FName",l_fname},{"FText",l_ftext},{0,0}},h[]={{"hook",l_hook},{"watch",l_watch},{"lifted",l_lifted},{"get",l_get},{"put",l_put},{"remove",l_remove},{"rename",l_rename},{"loadfile",l_loadf},{"list",l_list},{"log",l_log},{"now",l_now},{"notify",l_notify},{"pad",l_pad},{"net",l_net},{"u4lua",l_u4lua},{"u4lib",l_u4lib},{"u4keys",l_u4keys},{0,0}};
  lua_pushglobaltable(L);luaL_setfuncs(L,g,0);lua_pushinteger(L,0);lua_pushcclosure(L,l_findof,1);lua_setfield(L,-2,"FindFirstOf");lua_pushinteger(L,1);lua_pushcclosure(L,l_findof,1);lua_setfield(L,-2,"FindAllOf");lua_pop(L,1);
  luaL_newlib(L,h); lua_setglobal(L,"__mh");
  if(luaL_loadbufferx(L,eng_prelude,eng_prelude_len,"=madhouse","t")){eng_log("engine script: %s",lua_tostring(L,-1));return -1;}
  G.L=L; lua_pushvalue(L,LUA_REGISTRYINDEX); return run(L,1,0,30.0);
}

/* ---------- finding a safe once-a-frame moment ---------- */
#define VN 512
static void *vt_new[VN+2],**vt_old; static u8*vt_obj; static int vt_n,tick_slot=-1;
/* measured in short windows, so a loading screen only costs one window */
static struct{pthread_t t;int n,good,calls;double sum,first,err;}sl[VN];
static int is_unity; static int unity_lua(lua_State*L); static int is_gta,gta_lua(lua_State*L);
static float frame_dt;
static void frame(void){
  static int st; if(!G.ready||st<0)return;
  if(!st){ G.tid=pthread_self(); G.safe=0; if(!is_unity)find_libs(); if(!is_unity&&(!Lb.lib||!Lb.pad||!Lb.toname)){eng_log("stopped: Unreal's string library isn't in this game");st=-1;return;}
    if(!is_unity&&!is_gta){ static double w0; if(!w0){w0=plat_now();u4_n=pe_state?u4_any():0;} if(u4_n){int q=pe_state();if(!q&&plat_now()-w0<60){st=0;return;}if(q==1)u4_start();else{u4_n=0;eng_log("c++ mods: nothing of a PC mod can run here");}} }
    st=start_lua()||(is_gta?gta_lua(G.L):is_unity&&unity_lua(G.L))?-1:1; if(st>0&&!is_gta)crash_watch(); if(st<0){eng_log("stopped: scripts couldn't start");plat_notify("MADHOUSE: script mods couldn't start. See the game's log in MADHOUSE.");} return; }
  if(G.busy)return; lua_State*L=G.L; int top=lua_gettop(L); if(!is_unity)look_new(L); static int fn; if(fn==1)ld_step(100,""); if(u4_n){u4_frame(frame_dt);lua_settop(L,top);} lua_getfield(L,LUA_REGISTRYINDEX,"mh.onframe"); run(L,0,0,is_unity&&fn<2?60.0:5.0); if(fn<2)fn++; lua_settop(L,top);
}
__attribute__((used)) void *slot_entry(u64 n,float dt){
  void*go=vt_old[n];
  if(tick_slot<0){ double t=plat_now(); pthread_t me=pthread_self();
    if(!pthread_equal(sl[n].t,me)){sl[n].t=me;sl[n].n=0;__atomic_store_n(&sl[n].good,0,__ATOMIC_RELEASE);} sl[n].calls++;
    if(!(dt>0.0002f&&dt<1.0f))sl[n].n=0;
    else if(!sl[n].n){sl[n].n=1;sl[n].sum=0;sl[n].first=t;}
    else { sl[n].n++;sl[n].sum+=dt; double w=t-sl[n].first; if(w>=2){ double e=fabs(sl[n].sum/w-1); int g=sl[n].n>=30&&e<0.15; sl[n].err=e; __atomic_store_n(&sl[n].good,g?sl[n].good+1:0,__ATOMIC_RELEASE); sl[n].n=0; } }
  } else if((int)n==tick_slot){frame_dt=dt;frame();}
  return go;
}
static int in_text(void*p){return (u8*)p>=G.base&&(u8*)p<G.base+G.f.text;}
static int hook_frame(u8*o){
  vt_obj=o; vt_old=(void**)PTR(o,0); vt_n=0; while(vt_n<VN&&ok(vt_old+vt_n,8)&&in_text(vt_old[vt_n]))vt_n++; if(vt_n<20)return -1;
  vt_new[0]=vt_old[-2];vt_new[1]=vt_old[-1]; for(int i=0;i<vt_n;i++)vt_new[i+2]=slot_thunks+i*16;
  __atomic_store_n((void**)o,(void*)(vt_new+2),__ATOMIC_RELEASE);
  for(int tries=0;tries<12000;tries++){ usleep(100000); int best=-1; double err=1;
    for(int i=0;i<vt_n;i++)if(__atomic_load_n(&sl[i].good,__ATOMIC_ACQUIRE)>=2&&sl[i].err<err){err=sl[i].err;best=i;}
    if(tries==300||tries==1200){int used=0,top=0;for(int i=0;i<vt_n;i++){used+=sl[i].calls>0;if(sl[i].calls>sl[top].calls)top=i;}eng_log("still looking for the frame signal: %d of %d used, busiest %d (%d calls, off by %.0f%%)",used,vt_n,top,sl[top].calls,sl[top].err*100);}
    if(best>=0){ for(int i=0;i<vt_n;i++)if(i!=best)vt_new[i+2]=vt_old[i]; G.ready=1; __atomic_store_n(&tick_slot,best,__ATOMIC_RELEASE); ld_step(70,"Starting scripts"); eng_log("frame signal: slot %d of %d, its clock is within %.1f%% of real time",best,vt_n,err*100); return 0; } }
  __atomic_store_n((void**)o,(void*)vt_old,__ATOMIC_RELEASE); return -2;
}
int eng_boot(u8*base,const ue_profile*p){
  G.base=base;G.f=*p;G.safe=1;G.t0=plat_now(); if(pipe(G.pipe))return -1; eng_openlog();
  int same=0; for(int i=0;i<p->nck;i++)same+=ok(base+p->ck_at[i],8)&&PTR(base,p->ck_at[i])==base+p->ck_to[i];
  if(!p->nck||same*4<p->nck*3){eng_log("refused: this game isn't the version MADHOUSE studied");eng_why="it isn't the version MADHOUSE studied. Press Read again on the game's page";return -2;}
  if(!p->unreal){eng_why="this game doesn't use Unreal";eng_log("this game doesn't use Unreal, so scripts stay off");return -5;}
  int r=-1; for(int t=0;t<600;t++){ if(nobj()>5000&&!(r=probe_layout()))break; usleep(500000); }
  if(r){eng_log("refused: Unreal's layout couldn't be worked out (step %d)",-r);static char w[80];snprintf(w,sizeof w,"Unreal's layout couldn't be worked out (step %d)",-r);eng_why=w;return -3;}
  ld_step(45,"The game's objects are found"); eng_log("layout: super %x children %x props %x size %x default %x | name %x next %x dim %x flags %x offset %x type %x",G.super,G.children,G.cprops,G.size,G.cdo,G.ffname,G.ffnext,G.dim,G.pflags,G.poff,G.sub);
  u8*ec=slow_find("Engine","Class"),*en=0; for(int t=0;t<1200&&!en;t++){for(int i=0,n=nobj();ec&&i<n;i++){u8*o=obj_at(i);if(o&&!(O_FLAGS(o)&0x30)&&ok(O_CLASS(o),0x80)&&child_of(O_CLASS(o),ec)){en=o;break;}} if(!en)usleep(250000);}
  if(!en){eng_log("refused: the game's engine object never appeared");eng_why="the game's engine object never appeared";return -4;}
  r=hook_frame(en); if(r){eng_log("refused: no once-a-frame signal was found (%d)",r);eng_why="the game's frame clock wasn't found";return -6;} return 0;
}
#include "ue4ss.inc"
#include "unity.inc"
#include "gta4.inc"
