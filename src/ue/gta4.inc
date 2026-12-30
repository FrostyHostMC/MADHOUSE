/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
/* GTA IV as native PS5 code made from the Xbox 360 game (the PPSA94004 port and others built with ReXGlue). The original game's
 * memory sits in one block, big-endian, and every original function has an entry in a table behind it. So the game's own script
 * functions can be called here the way its script engine calls them. The original program is always the same one (USA, title
 * update 8), whichever build of the port runs it; everything below is checked in memory before anything is touched. */
#define X_IMAGE 0x82000000u
#define X_IMAGE_END 0x83300000u
#define X_CODE 0x82140000u
#define X_CODE_SIZE 0x94635Cu
#define X_NATIVES 0x831927A0u        /* { entries, size, first size, count }: hash of the name -> function */
#define X_THREAD 0x8319277Cu         /* the script that is running */
#define X_NEW 0x821B3510u            /* the game's own "new" */
static const u32 x_pool[3]={0x831D5388u,0x82FB0700u,0x82DE5A50u};   /* people, cars, things: { items, flags, count, item size } */
typedef void x_fn(u8*ctx,u8*base);
static u8*xb; static x_fn*x_wait; static u32 x_me,x_buf; static u8*x_ctx; static u32 x_str;
#define XBUF 65536
static u32 xg(u32 a){return __builtin_bswap32(*(volatile u32*)(xb+a));}
static void xp(u32 a,u32 v){*(volatile u32*)(xb+a)=__builtin_bswap32(v);}
static int xok(u32 a,int n){return a>=0x10000u&&a<0xFFFF0000u&&ok(xb+a,n);}
static x_fn**x_slot(u32 f){return f-X_CODE<X_CODE_SIZE&&!(f&3)?(x_fn**)(xb+X_IMAGE_END+(u64)(f-X_CODE)*2):0;}
static u32 x_hash(const char*s){u32 h=0;for(;*s;s++){u8 c=*s;if(c>='A'&&c<='Z')c+=32;else if(c=='\\')c='/';h+=c;h+=h<<10;h^=h>>6;}h+=h<<3;h^=h>>11;h+=h<<15;return h<2?h+2:h;}
static u32 x_find(u32 h){u32 t=xg(X_NATIVES),n=xg(X_NATIVES+4);if(!t||!n)return 0;u32 i=h%n,s=h;for(u32 k=0;k<n;k++){u32 e=xg(t+i*8);if(e==h)return xg(t+i*8+4);if(!e)return 0;s=((s>>1)&0x7FFFFFFF)+1;i=(i+s)%n;}return 0;}
/* registers the caller keeps nothing in, but the game's record of them is put back all the same */
#define X_KEEP 600
#define XR3(c) (*(u64*)(c))
#define XR1(c) (*(u64*)((c)+16))
static float xf(u32 v){float f;memcpy(&f,&v,4);return f;}
static u32 xi(double d){float f=(float)d;u32 v;memcpy(&v,&f,4);return v;}
/* call(hash, returns, kinds, ...). kinds: i f b s given, I F B S V written back by the game. returns: v i f b s V */
static u32 x_text(const char*s,size_t n){ if(n>4000)n=4000; if(x_str+n+1>XBUF)x_str=8192; u32 a=x_buf+x_str; memcpy(xb+a,s,n); xb[a+n]=0; x_str+=(u32)n+1; return a; }
static void x_pushs(lua_State*L,u32 a){ if(!xok(a,1)){lua_pushnil(L);return;} char b[1024];int n=0;while(n<1023&&(n%256||xok(a+n,1))&&xb[a+n]){b[n]=xb[a+n];n++;}lua_pushlstring(L,b,n); }
static int x_call(lua_State*L){
  u32 h=lua_type(L,1)==LUA_TSTRING?x_hash(lua_tostring(L,1)):(u32)luaL_checkinteger(L,1); const char*r=luaL_checkstring(L,2),*k=luaL_checkstring(L,3); int n=(int)strlen(k); if(n>24)return luaL_error(L,"too many values");
  if(!x_ctx)return luaL_error(L,"the game's functions can only be used while a script runs"); u32 f=x_find(h); x_fn**s=f?x_slot(f):0; if(!s||!*s){if(lua_type(L,1)==LUA_TSTRING)return luaL_error(L,"this version of the game has no %s",lua_tostring(L,1));return luaL_error(L,"this version of the game has no such function (%08X)",h);}
  u32 cx=x_buf,args=x_buf+128,outs=x_buf+256,ret=x_buf+1024; memset(xb+cx,0,1056); u32 at[24];
  for(int i=0;i<n;i++){ u32 v=0; int a=4+i; at[i]=outs+i*16; switch(k[i]){
      case 'i':v=(u32)(lua_isinteger(L,a)?lua_tointeger(L,a):lua_isboolean(L,a)?lua_toboolean(L,a):(lua_Integer)luaL_optnumber(L,a,0));break; case 'b':v=lua_isinteger(L,a)?lua_tointeger(L,a)!=0:lua_toboolean(L,a);break; case 'f':v=xi(luaL_optnumber(L,a,0));break;
      case 's':if(lua_isnoneornil(L,a))v=0;else{size_t z;const char*t=luaL_checklstring(L,a,&z);v=x_text(t,z);}break;
      case 'I':case 'B':xp(at[i],(u32)(lua_isboolean(L,a)?lua_toboolean(L,a):(lua_Integer)luaL_optnumber(L,a,0)));v=at[i];break; case 'F':xp(at[i],xi(luaL_optnumber(L,a,0)));v=at[i];break; case 'S':case 'V':v=at[i];break; default:return luaL_error(L,"unknown kind of value '%c'",k[i]); }
    xp(args+i*4,v); }
  xp(cx,ret);xp(cx+4,n);xp(cx+8,args); u8 keep[X_KEEP]; memcpy(keep,x_ctx,X_KEEP); XR3(x_ctx)=cx; (*s)(x_ctx,xb); memcpy(x_ctx,keep,X_KEEP);
  u32 nv=xg(cx+12); if(nv<=4)for(u32 i=0;i<nv;i++){u32 p=xg(cx+16+i*4);if(p)for(int j=0;j<3;j++)xp(p+j*4,xg(cx+32+i*16+j*4));}
  int out=0; switch(*r){case 'i':lua_pushinteger(L,(int32_t)xg(ret));out++;break;case 'b':lua_pushboolean(L,xg(ret)!=0);out++;break;case 'f':lua_pushnumber(L,xf(xg(ret)));out++;break;case 's':x_pushs(L,xg(ret));out++;break;case 'V':for(int j=0;j<3;j++)lua_pushnumber(L,xf(xg(ret+j*4)));out+=3;break;}
  luaL_checkstack(L,80,0); for(int i=0;i<n;i++)switch(k[i]){case 'I':lua_pushinteger(L,(int32_t)xg(at[i]));out++;break;case 'B':lua_pushboolean(L,xg(at[i])!=0);out++;break;case 'F':lua_pushnumber(L,xf(xg(at[i])));out++;break;case 'S':x_pushs(L,xg(at[i]));out++;break;case 'V':for(int j=0;j<3;j++)lua_pushnumber(L,xf(xg(at[i]+j*4)));out+=3;break;}
  return out; }
static int x_has(lua_State*L){lua_pushboolean(L,x_find(x_hash(luaL_checkstring(L,1)))!=0);return 1;}
static int x_lhash(lua_State*L){lua_pushinteger(L,(int32_t)x_hash(luaL_checkstring(L,1)));return 1;}
static int x_list(lua_State*L){ int w=(int)luaL_checkinteger(L,1); lua_newtable(L); if(w<0||w>2)return 1; u32 p=xg(x_pool[w]); if(!p||!xok(p,16))return 1; u32 fl=xg(p+4),n=xg(p+8); if(n>4000||!xok(fl,1))return 1; int c=0; for(u32 i=0;i<n;i++){u8 f=xb[fl+i];if(!(f&0x80)){lua_pushinteger(L,i<<8|f);lua_rawseti(L,-2,++c);}} return 1; }
static int x_addr(lua_State*L){ int w=(int)luaL_checkinteger(L,1); u32 h=(u32)luaL_checkinteger(L,2),i=h>>8; u32 p=w>=0&&w<3?xg(x_pool[w]):0; if(!p||!xok(p,16)||i>=xg(p+8)||!xok(xg(p+4)+i,1)||xb[xg(p+4)+i]!=(h&255))lua_pushinteger(L,0);else lua_pushinteger(L,(int32_t)(xg(p)+i*xg(p+12))); return 1; }
/* ---- bodies: limbs that are gone. A person is drawn from a list of bone matrices, and one job of the game's (X_BONES) turns that
 * list into what the graphics chip gets. Just while that job reads the list, everything past a cut is shrunk into the joint; right
 * after, the list is as it was. So the game's physics and animation never see a change, and nothing has to be repaired. The job runs
 * on the game's worker threads too: an entry is complete before its skeleton number is written, and one that isn't renewed for a
 * while no longer counts, because the game hands the memory of someone who is gone to somebody else. */
#define X_BONES 0x821BE0C0u
#define XCUTS 96
static struct{u32 skel;int n;double until;u8 to[128];}x_cut[XCUTS]; static x_fn*x_bones;
static u32 xh(u32 a){return __builtin_bswap16(*(volatile u16*)(xb+a));}
static u32 x_list_raw(u32 sk,int*n){ u32 d=xg(sk+4); *n=(int)xh(d+20); return xg(xg(sk+24)+xh(sk+34)*8); }          /* the game is about to read the very same */
static u32 x_list_of(u32 sk,int*n){ u32 d; if(!xok(sk,40)||!(d=xg(sk+4))||!xok(d,40))return 0; *n=(int)xh(d+20); u32 k=xg(sk+24); if(*n<1||*n>128||!k||!xok(k+xh(sk+34)*8,8))return 0; u32 m=xg(k+xh(sk+34)*8); return m&&xok(m,16)&&xok(m+(u32)*n*64-16,16)?m:0; }
static volatile int x_drew;
static void x_boneshook(u8*c,u8*b){
  u32 p=(u32)XR3(c),sk=0; int e=-1,n=0; if(p>=0x10000u)sk=xg(p+4);
  if(sk)for(int i=0;i<XCUTS;i++)if(__atomic_load_n(&x_cut[i].skel,__ATOMIC_ACQUIRE)==sk&&x_cut[i].until>plat_now()){e=i;break;}
  u32 m=e>=0?x_list_raw(sk,&n):0; if(m<0x10000u||n!=x_cut[e].n){x_bones(c,b);return;}
  u8 was[128*64]; u8 to[128]; memcpy(was,xb+m,(size_t)n*64); memcpy(to,x_cut[e].to,n);
  /* a thousandth instead of nothing: a flat matrix has no length to divide by */
  for(int i=0;i<n;i++)if(to[i]<n){ u32 a=m+(u32)i*64; for(int r=0;r<3;r++)for(int q=0;q<3;q++)xp(a+r*16+q*4,xi(r==q?0.001:0)); memcpy(xb+a+48,was+to[i]*64+48,12); }
  { static int said; if(!said){said=1;x_drew=1;} } x_bones(c,b); memcpy(xb+m,was,(size_t)n*64);
}
static u32 x_guest(u32 f,u32 r3){ x_fn**s=x_slot(f); if(!s||!*s)return 0; u8 keep[X_KEEP]; memcpy(keep,x_ctx,X_KEEP); XR3(x_ctx)=r3; (*s)(x_ctx,xb); u32 r=(u32)XR3(x_ctx); memcpy(x_ctx,keep,X_KEEP); return r; }
static u32 x_ent(int w,u32 h){ u32 i=h>>8,p=xg(x_pool[w]); return !p||!xok(p,16)||i>=xg(p+8)||!xok(xg(p+4)+i,1)||xb[xg(p+4)+i]!=(h&255)?0:xg(p)+i*xg(p+12); }
/* someone's skeleton, asked for the way the game does it */
static const char*x_no=""; static u32 x_skel(u32 h){ u32 o=x_ent(0,h),vt,f; x_no="nobody there"; if(!o||!x_ctx||!xok(o,260)||!(vt=xg(o))||!xok(vt+156,4))return 0; x_no="the body has no fragments"; f=x_guest(xg(vt+156),o); u32 sk;
  if(f){u32 v2=xok(f,4)?xg(f):0; if(!v2||!xok(v2+224,4))return 0; sk=x_guest(xg(v2+224),f);}else{x_no="the body isn't loaded";sk=xg(o+256);} if(f&&sk)x_no="its bones can't be read"; int n; return x_list_of(sk,&n)?sk:0; }
static int x_tag(u32 sk,u32 id){ u32 d=xg(sk+4); int n=(int)xh(d+20); if(!(xg(d+28)&2))return (int)id<n?(int)id:-1; u32 t=xg(d+32),c=xh(d+36); if(c>512||!xok(t,c*4))return -1; for(u32 i=0;i<c;i++)if(xh(t+i*4)==id){int x=(int)xh(t+i*4+2);return x<n?x:-1;} return -1; }
static int x_under(u32 par,int i,int j){ for(int k=0;k<130&&i>=0;k++){ if(i==j)return 1; if(!i)return 0; i=(int)xg(par+(u32)i*4); } return 0; }
static int x_put(u32 sk,int n,const u8*to){ int at=-1; double t=plat_now(); for(int i=0;i<XCUTS;i++){if(x_cut[i].skel==sk){at=i;break;}if(at<0&&(!x_cut[i].skel||x_cut[i].until<t-1))at=i;} if(at<0)return 0;
  if(x_cut[at].skel!=sk){__atomic_store_n(&x_cut[at].skel,0,__ATOMIC_RELEASE);x_cut[at].n=n;} memcpy(x_cut[at].to,to,n); x_cut[at].until=t+2; __atomic_store_n(&x_cut[at].skel,sk,__ATOMIC_RELEASE);
  if(!x_bones){x_fn**s=x_slot(X_BONES);if(!s||!*s)return 0;x_bones=*s;__atomic_store_n(s,(x_fn*)x_boneshook,__ATOMIC_RELEASE);eng_log("bodies: connected");} return 1; }
/* cut(ped, bone, only): everything past the bone goes, or everything else does. Returns the skeleton to renew it with */
static int x_lcut(lua_State*L){ u32 h=(u32)luaL_checkinteger(L,1); u32 id=(u32)luaL_checkinteger(L,2); int only=lua_toboolean(L,3); u32 sk=x_skel(h); if(!sk){lua_pushnil(L);lua_pushstring(L,x_no);return 2;} int j=x_tag(sk,id); u32 d=xg(sk+4),par=xg(d+4); int n=(int)xh(d+20); if(j<=0||!xok(par,n*4)){lua_pushnil(L);lua_pushfstring(L,"no such bone (%d of %d)",j,n);return 2;}
  u8 to[128]; memset(to,255,sizeof to); if(!only)for(int i=0;i<XCUTS;i++)if(x_cut[i].skel==sk&&x_cut[i].until>plat_now()&&x_cut[i].n==n)memcpy(to,x_cut[i].to,n);
  for(int i=0;i<n;i++)if(x_under(par,i,j)!=only)to[i]=(u8)j; if(!x_put(sk,n,to)){lua_pushnil(L);lua_pushstring(L,"too many at once");return 2;} lua_pushinteger(L,sk); return 1; }
/* renew(ped, skeleton): false once this isn't the same body any more */
static int x_lrenew(lua_State*L){ if(x_drew==1){x_drew=2;eng_log("bodies: the first one is drawn without its part");} u32 sk=x_skel((u32)luaL_checkinteger(L,1)); int ok_=0; if(sk&&sk==(u32)luaL_checkinteger(L,2))for(int i=0;i<XCUTS;i++)if(x_cut[i].skel==sk){x_cut[i].until=plat_now()+2;ok_=1;} lua_pushboolean(L,ok_); return 1; }
static int x_lmend(lua_State*L){ u32 sk=(u32)luaL_checkinteger(L,1); for(int i=0;i<XCUTS;i++)if(x_cut[i].skel==sk)x_cut[i].until=0; return 0; }
static int x_lbone(lua_State*L){ u32 sk=x_skel((u32)luaL_checkinteger(L,1)); if(!sk)return 0; int j=x_tag(sk,(u32)luaL_checkinteger(L,2)); u32 g=xg(sk+20)+(u32)j*64; if(j<0||!xok(g,64))return 0; for(int i=0;i<3;i++)lua_pushnumber(L,xf(xg(g+48+i*4))); return 3; }
/* ---- Windows plugins: x86win.inc runs them, this is their way to the game's functions ---- */
#include <sys/mman.h>
static void*plat_mem(size_t n){void*p=mmap(0,n,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0);return p==MAP_FAILED?0:p;} static void plat_unmem(void*p,size_t n){munmap(p,n);}
#include "x86win.inc"
extern const char eng_gta4s[];extern const unsigned eng_gta4s_len;
/* how many values, and of which kinds, a function takes: from the same list the other scripts use. NAME=returns+values ... */
static const char*w_kinds(u32 h,int n){ static struct{u32 h;const char*at;}*T; static int nt; if(!T){ const char*e=eng_gta4s+eng_gta4s_len; int c=0; for(const char*q=eng_gta4s;q<e;q++)c+=*q=='\n'; T=calloc((size_t)c+1,sizeof*T); if(!T)return 0; for(const char*q=eng_gta4s;q<e&&nt<=c;){ const char*z=memchr(q,'=',(size_t)(e-q)); if(!z)break; char b[96]; snprintf(b,sizeof b,"%.*s",(int)(z-q>95?95:z-q),q); T[nt].h=x_hash(b);T[nt++].at=z+1; q=memchr(z,'\n',(size_t)(e-z)); if(!q)break; q++; } }
  static char k[32]; for(int i=0;i<nt;i++)if(T[i].h==h){ for(const char*q=T[i].at;*q&&*q!='\n';){ size_t l=strcspn(q," \r\n"); if((int)l==n+1&&l<32){memcpy(k,q,l);k[l]=0;return k;} q+=l; while(*q==' ')q++; if(*q=='\r')break; } } return 0; }
static int w_ptr(u32 v){return v>=G_TEB&&v<GZ-16;}
static int w_native(u32 h,const char*name,int n,const u32*a,u32*ret){
  (void)name; if(!x_ctx)return 0; u32 f=x_find(h); x_fn**s=f?x_slot(f):0; if(!s||!*s){ static u32 told[32];static int nt; int i=0; while(i<nt&&told[i]!=h)i++; if(i==nt&&nt<32){told[nt++]=h;eng_log("%s: this version of the game has no %s",W->mod,*name?name:"function it asks for");} return 1; }
  const char*k=w_kinds(h,n); u32 cx=x_buf,args=x_buf+128,outs=x_buf+256,rt=x_buf+1024; memset(xb+cx,0,1056); char c[24];
  for(int i=0;i<n;i++){ u32 v=a[i],at=outs+(u32)i*16; char t=k?k[i+1]:'i'; if(t>='A'&&t<='Z'){if(!w_ptr(v))t='i';} else if(t=='s'){if(!w_ptr(v)){t='i';v=0;}} else if(!k&&w_ptr(v))t=isprint(GM[v])&&isprint(GM[v+1])?'s':'I'; c[i]=t;
    if(t=='s'){const char*z=gs(v);v=x_text(z,strlen(z));} else if(t=='V'){for(u32 j=0;j<3;j++)xp(at+j*4,g32(v+j*4));v=at;} else if(t>='A'&&t<='Z'){xp(at,g32(v));v=at;} xp(args+(u32)i*4,v); }
  xp(cx,rt);xp(cx+4,(u32)n);xp(cx+8,args); u8 keep[X_KEEP]; memcpy(keep,x_ctx,X_KEEP); XR3(x_ctx)=cx; (*s)(x_ctx,xb); memcpy(x_ctx,keep,X_KEEP);
  u32 nv=xg(cx+12); if(nv<=4)for(u32 i=0;i<nv;i++){u32 p=xg(cx+16+i*4);if(p)for(u32 j=0;j<3;j++)xp(p+j*4,xg(cx+32+i*16+j*4));}
  for(int i=0;i<n;i++){ u32 at=outs+(u32)i*16; if(c[i]=='V')for(u32 j=0;j<3;j++)p32(a[i]+j*4,xg(at+j*4)); else if(c[i]=='S'){u32 z=xg(at);char b[600];int q=0;if(z&&xok(z,1))while(q<599&&xok(z+(u32)q,1)&&xb[z+(u32)q]){b[q]=(char)xb[z+(u32)q];q++;}b[q]=0;p32(a[i],w_text(b));} else if(c[i]>='A'&&c[i]<='Z')p32(a[i],xg(at)); }
  if(k&&*k=='s'){u32 z=xg(rt);char b[600];int q=0;if(z&&xok(z,1))while(q<599&&xok(z+(u32)q,1)&&xb[z+(u32)q]){b[q]=(char)xb[z+(u32)q];q++;}b[q]=0;ret[0]=w_text(b);return 1;}
  for(u32 j=0;j<3;j++)ret[j]=xg(rt+j*4); return k&&*k=='V'?3:1; }
static lua_State*w_L; static int w_key(wplug*p,int vk){ (void)p; lua_State*L=w_L; if(!L||lua_type(L,-1)!=LUA_TFUNCTION)return 0; lua_pushvalue(L,-1); lua_pushinteger(L,vk); if(lua_pcall(L,1,1,0)){lua_pop(L,1);return 0;} int r=lua_toboolean(L,-1); lua_pop(L,1); return r; }
/* plugin(mod, folder, file) -> number, or nil and why. run(number, key function) -> 0 running, 1 finished, -1 and why */
static wplug*w_all[16]; static int w_n;
static int w_lplugin(lua_State*L){ char why[200]=""; if(w_n==16){lua_pushnil(L);lua_pushstring(L,"there are too many plugins");return 2;} w_L=0; wplug*p=w_start(luaL_checkstring(L,1),luaL_checkstring(L,2),luaL_checkstring(L,3),why,sizeof why); if(!p){lua_pushnil(L);lua_pushstring(L,why);return 2;} w_all[w_n++]=p; lua_pushinteger(L,w_n); return 1; }
static int w_lrun(lua_State*L){ int i=(int)luaL_checkinteger(L,1)-1; lua_settop(L,2); if(i<0||i>=w_n)return 0; w_L=L; int r=w_frame(w_all[i],.003); w_L=0; lua_settop(L,2); lua_pushinteger(L,r); lua_pushstring(L,r<0?w_all[i]->why:w_all[i]->nreg?"":w_all[i]->need); return 2; }
extern const char eng_gta4[],eng_gta4o[];extern const unsigned eng_gta4_len,eng_gta4o_len;
static int gta_lua(lua_State*L){
  static const luaL_Reg f[]={{"call",x_call},{"has",x_has},{"hash",x_lhash},{"list",x_list},{"addr",x_addr},{"cut",x_lcut},{"renew",x_lrenew},{"mend",x_lmend},{"bone",x_lbone},{"plugin",w_lplugin},{"run",w_lrun},{0,0}}; luaL_newlib(L,f);lua_setfield(L,LUA_REGISTRYINDEX,"gta"); lua_pushlstring(L,eng_gta4s,eng_gta4s_len);lua_setfield(L,LUA_REGISTRYINDEX,"gta.sigs");lua_pushlstring(L,eng_gta4o,eng_gta4o_len);lua_setfield(L,LUA_REGISTRYINDEX,"gta.other");
  static const struct{const char*n;const char*s;const unsigned*z;}S[]={{"=cil",eng_cil,&eng_cil_len},{"=bcl",eng_bcl,&eng_bcl_len},{"=gta4",eng_gta4,&eng_gta4_len}};
  for(int i=0;i<3;i++){if(luaL_loadbufferx(L,S[i].s,*S[i].z,S[i].n,"t")){eng_log("%s",lua_tostring(L,-1));return -1;}lua_pushvalue(L,LUA_REGISTRYINDEX);if(run(L,1,0,30.0))return -1;} return 0; }
/* Every waiting script calls the game's own WAIT once a frame. One of them carries our frame; it keeps that job while it lives. While
 * mods run, the game sees a script of our own as the running one, so what they make never belongs to, or ends with, a mission. */
static void x_first(u8*c,u32 th){ u8 keep[X_KEEP]; memcpy(keep,c,X_KEEP); XR3(c)=XBUF+256; (*x_slot(X_NEW))(c,xb); x_buf=(u32)XR3(c); memcpy(c,keep,X_KEEP); if(!x_buf||!xok(x_buf,8)||!xok(x_buf+XBUF,8)){x_buf=0;return;} x_str=8192; memset(xb+x_buf,0,XBUF+256);
  x_me=x_buf+XBUF; memcpy(xb+x_me,xb+th,156); xp(x_me+4,0x4D480001u); xp(x_me+12,0); memcpy(xb+x_me+92,"madhouse",9); }
static void x_waithook(u8*c,u8*b){
  static u32 lead; static double last; static int dead,seen; u32 arg=(u32)XR3(c); u32 th=xg(X_THREAD);
  if(!dead&&th&&x_me!=th&&xg(th+12)==1&&!G.busy){ u32 id=xg(th+4); double t=plat_now(); if(id!=lead&&t-last>0.4)lead=id;
    if(id==lead){ last=t; if(!x_buf)x_first(c,th); if(!x_buf){dead=1;eng_log("stopped: the game gave no memory for scripts");}
      else if(seen<90)seen++; else { xp(X_THREAD,x_me); x_ctx=c; frame(); x_ctx=0; xp(X_THREAD,th); } } }
  XR3(c)=arg; x_wait(c,b); }
int eng_boot_gta(void){
  G.t0=plat_now();G.safe=1;is_unity=1;is_gta=1;if(pipe(G.pipe))return -1;eng_openlog(); u32 f=0; x_fn**s=0; int big=0;
  for(int t=0;t<2400&&!s;t++){ if(t)usleep(500000);
    for(int n=32;n<47&&!s;n++){ xb=(u8*)(1ull<<n); if(!ok(xb+X_NATIVES,16)||!ok(xb+X_IMAGE_END,8))continue; big=1; u32 e=xg(X_NATIVES),z=xg(X_NATIVES+4),c=xg(X_NATIVES+12); if(z<2000||z>20000||c<2000||c>z||!xok(e,z*8>4096?4096:z*8))continue;
      f=x_find(x_hash("WAIT")); s=f?x_slot(f):0; if(s&&(!ok(s,8)||!*s))s=0; if(s)eng_log("GTA IV: %u of the game's own script functions found",c); } }
  if(!s){eng_log(big?"refused: the game's script functions didn't appear":"refused: this isn't the version MADHOUSE knows");eng_why=big?"the game's script functions didn't appear":"MADHOUSE doesn't know this version of the game";return -2;}
  if(!x_find(x_hash("GET_PLAYER_ID"))||!*x_slot(X_NEW)){eng_log("refused: the game's functions aren't where they belong");eng_why="the game's functions aren't where they belong";return -3;}
  x_wait=*s; G.ready=1; __atomic_store_n(s,(x_fn*)x_waithook,__ATOMIC_RELEASE); eng_log("frame signal: the game's own WAIT"); return 0;
}
