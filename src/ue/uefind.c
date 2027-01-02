/* MADHOUSE. Copyright (C) 2026 StoneByte. GPL-3.0-or-later, see NOTICE. */
#include "uefind.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

const char *const got_name[GOT_N]={"sceAgcDcbSetFlip","sceVideoOutRegisterBuffers2","sceVideoOutSetBufferAttribute2","sceVideoOutSetFlipRate","sceVideoOutSubmitFlip","sceVideoOutUnregisterBuffers","scePadReadState","scePadRead"};
static const char *const got_nid[GOT_N]={"YUeqkyT7mEQ","rKBUtgRrtbk","PjS5uASwcV8","CBiu4mCE1DA","U46NwOiJpys","N5KDtkIjjJ4","YndgXqQVV7c","q1cHNfGycLI"};
typedef struct { uint64_t va, fs, ms, fo; uint32_t type, fl; } seg;
typedef struct { uint64_t key; int n; } tally;
typedef struct { tally *t; int cap; } votes;

static uint16_t r16(const uint8_t *p){uint16_t v;memcpy(&v,p,2);return v;}
static uint32_t r32(const uint8_t *p){uint32_t v;memcpy(&v,p,4);return v;}
static uint64_t r64(const uint8_t *p){uint64_t v;memcpy(&v,p,8);return v;}

static int vinit(votes *v,int cap){v->cap=cap;v->t=calloc(cap,sizeof *v->t);return v->t?0:-1;}
static void vote(votes *v,uint64_t k){
  uint32_t h=(uint32_t)((k*0x9E3779B97F4A7C15ull)>>40)%v->cap;
  for(int i=0;i<v->cap;i++,h=(h+1)%v->cap){
    if(!v->t[h].n){v->t[h].key=k;v->t[h].n=1;return;}
    if(v->t[h].key==k){v->t[h].n++;return;}
  }
}
static void top2(votes *v,tally *a,tally *b){
  memset(a,0,sizeof*a);memset(b,0,sizeof*b);
  for(int i=0;i<v->cap;i++){tally*t=&v->t[i];if(t->n>a->n){*b=*a;*a=*t;}else if(t->n>b->n)*b=*t;}
}
typedef struct { int fd; ue_reader fn; void *u; } src;      /* a file, or the program as it lies in memory */
static int rd(const src*S,uint64_t off,void *dst,uint64_t n){
  uint8_t*d=dst; int fd=S->fd; if(S->fn)return S->fn(S->u,off,dst,n);
  while(n){ssize_t k=pread(fd,d,n>8<<20?8<<20:n,off);if(k<=0)return -1;d+=k;off+=k;n-=k;}
  return 0;
}

/* test  [r+X+1],0x04 and [r+X+2],0x40 (native? has out params?) is how the
 * dispatcher reads a function's flags; then it calls through [r+Y] */
static int looks_dispatch(const uint8_t *t,uint64_t tn,uint64_t f,int *flags,int *func){
  uint64_t e=f+0x900<tn?f+0x900:tn; uint8_t nat[0x200]={0},out[0x200]={0},ld[16][0x140]={{0}}; int call=0,cd=0; uint16_t by[0x200]={0};
  for(uint64_t i=f;i+13<e;i++){
    const uint8_t*p=t+i; int rx=i>f&&(p[-1]&0xF0)==0x40?p[-1]:0;
    if((p[0]==0xF6||p[0]==0xF7)&&(p[1]&0xF8)==0x80&&((p[1]&7)!=4||p[2]==0x24)){ /* rsp and r12 need one byte more */
      int k=(p[1]&7)==4,r=(p[1]&7)|(rx&1?8:0); uint32_t d=r32(p+2+k); if(k&&r!=12)continue;
      if(d>=0x80&&d<0x100){
        if(p[0]==0xF6){ if(p[6+k]==4&&d) nat[d-1]=1; if(p[6+k]==0x40&&d>1) {out[d-2]=1;by[d-2]|=1<<r;} }
        else { uint32_t m=r32(p+6+k); if(m==0x400) nat[d]=1; if(m==0x400000) {out[d]=1;by[d]|=1<<r;} }
      }
    }
    if(p[0]==0xFF&&(p[1]&0xF8)==0x90&&(p[1]&7)!=4){uint32_t d=r32(p+2);if(d>=0x98&&d<0x140&&!(d&7))call=d;}
    if(p[0]==0x41&&p[1]==0xFF&&(p[2]&0xF8)==0x90&&(p[2]&7)!=4){uint32_t d=r32(p+3);if(d>=0x98&&d<0x140&&!(d&7))call=d;}
    if((rx&8)&&p[0]==0x8B&&(p[1]&0xC0)==0x80&&((p[1]&7)!=4||p[2]==0x24)){ int k=(p[1]&7)==4,r=(p[1]&7)|(rx&1?8:0); uint32_t d=r32(p+2+k); if(r!=5&&!(k&&r!=12)&&d<0x140&&!(d&7)&&ld[r][d]<255)ld[r][d]++; }
  }
  for(int x=0x80;x<0xF0;x+=4) if(nat[x]&&out[x]&&call>x&&call<x+0x48){*flags=x;*func=call;return 1;}
  /* newer engines take the address out of the function first, or hand the function to a helper. From Unreal 4 on it lies 0x28 past the flags;
   * only when the code reads another pointer there, over and over, is that one believed */
  for(int x=0x80;x<0xF0;x+=4) if(nat[x]&&out[x]){ cd=x+0x28; for(int r=0;r<16;r++) if(by[x]>>r&1&&!ld[r][x+0x28]) for(int d=x+0x20;d<x+0x40&&d<0x140;d+=8) if(ld[r][d]>=2)cd=d; *flags=x;*func=cd;return 1; }
  return 0;
}

static int fo_of(const seg*l,int n,uint64_t va,uint64_t*o){
  for(int i=0;i<n;i++)if(va>=l[i].va&&va<l[i].va+l[i].fs){*o=l[i].fo+va-l[i].va;return 1;}
  return 0;
}
/* lea r,[list]; cmp index,[r+0x24]; p=[r+0x10]; item=p[index>>16]+(index&0xFFFF)*size */
static int list_by_ref(const uint8_t *p,int *st){
  int r=((p[2]>>3)&7)|(p[0]&4?8:0),num=0,obj=0,mul=0,sh=0,pick=0,s16=0;
  for(int k=7;k<52;k++){const uint8_t*w=p+k; int x=w[0]>=0x40&&w[0]<0x50?w[0]:0; const uint8_t*q=x?w+1:w; int b=((q[1]&7)|(x&1?8:0)),d8=(q[1]&0xC0)==0x40&&(q[1]&7)!=4;
    int sib=(q[1]&0xC7)==0x44&&(q[2]&0x3F)==0x24&&(x&1)&&r==12; if(sib){b=12;d8=1;} int8_t d=(int8_t)q[sib?3:2];
    if(!num&&(q[0]==0x3B||q[0]==0x39)&&d8&&b==r&&d==0x24)num=1;
    if(!obj&&(x&8)&&q[0]==0x8B&&d8&&b==r&&d==0x10)obj=1;
    if(!mul&&(x&8)&&q[0]==0x8D&&(q[1]&7)==4&&q[1]<0xC0&&(q[2]&7)==((q[2]>>3)&7)&&(x&1)==((x>>1)&1)){int c=q[2]>>6;if(c==1)mul=3;else if(c==2)mul=5;}
    if(q[0]==0xC1&&(q[1]&0xF8)==0xE0&&q[2]<8&&!sh)sh=q[2];
    if(q[0]==0xC1&&((q[1]&0xF8)==0xE8||(q[1]&0xF8)==0xF8)&&q[2]==16)s16=1;
    if((x&8)&&(q[0]==3||q[0]==0x8B)&&(q[1]&0xC7)==4&&(q[2]>>6)==3)pick=1; }
  if(!num||!obj||!pick||!s16||!sh)return 0; *st=(mul?mul:1)<<sh; return *st>=16&&*st<=48;
}
/* ---- the same two tables, found by their contents ---- */
typedef struct { ue_reader mem; void *u; uint64_t base; } lrd;
static int lget(lrd *l,uint64_t a,void*o,uint64_t n){ return a<0x10000||a>>47||l->mem(l->u,a-l->base,o,n)?-1:0; }
/* list -> blocks of 65536 entries -> entry -> object, and an object knows its own place in the list (at 0xC) */
static int live_items(lrd*l,uint64_t list,uint32_t num,int*st,int*at){
  static const int ST[]={24,32,20,16,40,48},AT[]={0,8}; uint64_t c0; if(lget(l,list,&c0,8)||!c0||c0&7)return 0; uint8_t b[48*48]; if(lget(l,c0,b,sizeof b))return 0;
  for(int a=0;a<2;a++)for(int s=0;s<6;s++){ int good=0,bad=0; if(AT[a]+8>ST[s])continue; for(uint32_t i=0;i<48&&i<num&&bad<3;i++){ uint64_t o; memcpy(&o,b+i*ST[s]+AT[a],8); if(!o)continue; uint8_t h[16]; if(o&7||lget(l,o,h,16)){bad++;continue;} if(r32(h+12)==i&&r64(h))good++; else bad++; } if(good>=12&&!bad){*st=ST[s];*at=AT[a];return 1;} }
  return 0; }
int ue_live(ue_reader mem,void*u,uint64_t base,uint64_t lo,uint64_t hi,ue_profile*o){
  lrd l={mem,u,base}; enum{W=1<<20}; uint8_t*b=malloc(W+64); if(!b)return -1; int gi=o->items!=0&&o->stride,gn=o->names!=0; uint64_t items=0,names=0; int st=0,at=0;
  for(uint64_t v=lo&~7ull;v<hi&&!(items&&names);v+=W){ uint64_t n=hi-v<W+64?hi-v:W+64; if(mem(u,v,b,n)){ if(n<=64)break; continue; }
    for(uint64_t k=0;k+48<=n&&k<W;k+=8){ uint64_t p=r64(b+k); if(p<0x10000||p>>47||p&7)continue;
      if(!items){ uint32_t mx=r32(b+k+16),nu=r32(b+k+20),mc=r32(b+k+24),nc=r32(b+k+28); /* list, spare, most, now, most blocks, blocks now */
        if(nu>=1000&&mx>=nu&&mx<=1u<<27&&mc==((mx+65535)>>16)&&nc<=mc&&nc>=((nu+65535)>>16)&&nc<=((nu+65535)>>16)+1&&live_items(&l,p,nu,&st,&at))items=v+k; }
      if(!names&&!(p&0xF)){ uint8_t h[24]; uint32_t cb=r32(b+(k>=8?k-8:0)),cu=r32(b+(k>=8?k-4:0)); if(k>=8&&cb<8192&&cu<=131072&&!(cu&1)&&!lget(&l,p,h,24)){ for(int z=2;z<=6&&!names;z+=2) if(!memcmp(h+z,"None",4)&&(r16(h+z-2)>>6)==4&&!(r16(h+z-2)&1)){ int e=z+4; e+=e&1; while(e&1)e++; if(!memcmp(h+e+2,"Byte",4)||!memcmp(h+e+4,"Byte",4))names=v+k; } } } } }
  free(b); if(items){o->items=items;o->stride=st;o->obj_at=at;o->items_v=1000;} if(names&&names>=0x10){o->names=names-0x10;o->nblk=0x10;o->names_v=1000;}
  return (items||gi)&&(names||gn)?0:-1; }
#define FAIL(...) do{snprintf(err,errn,__VA_ARGS__);goto done;}while(0)
int ue_find(const char *path,ue_profile *o,char *err,int errn){return ue_find_in(path,0,0,o,err,errn);}
/* The head of eboot.bin can always be read, also when the rest is locked. mem reads the running program instead, by its own addresses */
int ue_find_in(const char *path,ue_reader mem,void *u,ue_profile *o,char *err,int errn){
  int fd=open(path,O_RDONLY),rc=-1; src S={fd,0,0}; uint64_t mem_base=u?*(uint64_t*)u:0; uint8_t *text=0,*dyn=0,*rel=0; uint64_t *ptr=0; votes A={0},N={0},F={0},P={0};
  memset(o,0,sizeof*o); err[0]=0;
  if(fd<0) FAIL("the game's eboot.bin can't be opened");
  uint8_t h[0x1000]; if(rd(&S,0,h,sizeof h)) FAIL("eboot.bin is too small");
  uint64_t eh=0; int selfn=0;
  if(memcmp(h,"\x7f""ELF",4)){ selfn=r16(h+0x18); eh=0x20+(uint64_t)selfn*32;
    if(selfn>64||eh+0x40>sizeof h||memcmp(h+eh,"\x7f""ELF",4)) FAIL("eboot.bin isn't a PS5 program MADHOUSE can read"); }
  uint64_t pho=r64(h+eh+0x20); int pn=r16(h+eh+0x38); seg s[40]; if(pn>40)pn=40;
  if(eh+pho+pn*56>sizeof h) FAIL("eboot.bin has an unexpected header");
  for(int i=0;i<pn;i++){const uint8_t*q=h+eh+pho+i*56; s[i]=(seg){r64(q+16),r64(q+32),r64(q+40),r64(q+8),r32(q),r32(q+4)};
    if(selfn){int ok=0; for(int k=0;k<selfn;k++){const uint8_t*z=h+0x20+k*32;uint64_t pr=r64(z);
      if((pr&0x800)&&((pr>>20)&0xfff)==(uint64_t)i){ if(pr&0xA&&s[i].type==1&&!mem) FAIL("eboot.bin is still encrypted or packed; this needs a decrypted copy"); s[i].fo=r64(z+8);ok=1;break;}}
      if(!ok&&s[i].type!=1)s[i].fo=~0ull; } }
  if(mem){S.fn=mem;S.u=u;for(int i=0;i<pn;i++)s[i].fo=s[i].type==1?s[i].va:~0ull;}
  seg *tx=0,*dy=0; uint64_t wlo=~0ull,whi=0; int nload=0; seg ld[8];
  for(int i=0;i<pn;i++){ if(s[i].type==1&&nload<8){ld[nload++]=s[i]; if(!tx&&(s[i].fl&1))tx=&s[i]; if(s[i].fl&2){if(s[i].va<wlo)wlo=s[i].va;if(s[i].va+s[i].ms>whi)whi=s[i].va+s[i].ms;}} if(s[i].type==2)dy=&s[i]; }
  if(!tx||!dy||!whi) FAIL("eboot.bin has no code to study");
  { struct stat z; if(fstat(fd,&z)) FAIL("the game's eboot.bin can't be read"); uint64_t mx=mem?1ull<<30:(uint64_t)z.st_size;
    if(tx->va||tx->fs>mx||dy->fs>1<<20||whi<wlo||whi-wlo>1ull<<30) FAIL("eboot.bin has an unexpected layout"); }
#define FO(VA,out) fo_of(ld,nload,(VA),&(out))
  uint64_t dfo; if(dy->fo==~0ull){ if(!FO(dy->va,dfo)) FAIL("no link table"); } else dfo=dy->fo;
  dyn=malloc(dy->fs); if(!dyn||rd(&S,dfo,dyn,dy->fs)) FAIL("couldn't read the link table");
  uint64_t ra=0,rn=0,ja=0,jn=0,sy=0,sr=0; for(uint64_t i=0;i+16<=dy->fs;i+=16){uint64_t t=r64(dyn+i),v=r64(dyn+i+8); if(t==7)ra=v; if(t==8)rn=v; if(t==0x17)ja=v; if(t==2)jn=v; if(t==6)sy=v; if(t==5)sr=v;}
  uint64_t rfo; if(!ra||!rn||rn>1ull<<30||!FO(ra,rfo)) FAIL("the game has no relocation list to read");
  /* 0. which system calls the game uses, and where it keeps their addresses */
  for(int pass=0;pass<2;pass++){ uint64_t a=pass?ra:ja,n=pass?rn:jn,fo,f1,f2; if(!a||!n||n>1ull<<30||!FO(a,fo)||!sy||!sr||!FO(sy,f1)||!FO(sr,f2))continue; uint8_t*q=malloc(24*4096);if(!q)break;
    for(uint64_t at=0;at<n;){uint64_t z=n-at;if(z>24*4096)z=24*4096;if(rd(&S,fo+at,q,z))break; for(uint64_t k=0;k+24<=z;k+=24){uint64_t w=r64(q+k),i=r64(q+k+8);uint32_t t=(uint32_t)i;if(t!=7&&t!=6)continue; uint8_t e[4];char nm[16]; if((i>>32)>1u<<20||rd(&S,f1+(i>>32)*24,e,4)||rd(&S,f2+r32(e),nm,12))continue; for(int g=0;g<GOT_N;g++)if(!memcmp(nm,got_nid[g],11)&&nm[11]=='#'&&!o->got[g]&&w>=wlo&&w+8<=whi)o->got[g]=w;} at+=z;} free(q);}
  uint64_t tn=tx->fs; text=malloc(tn+64); if(!text) FAIL("not enough free memory"); memset(text+tn,0,64);
  if(rd(&S,tx->fo,text,tn)) FAIL("couldn't read the game's code");

  uint64_t cells=(whi-wlo)/8+1; ptr=calloc(cells,8); if(!ptr) FAIL("not enough free memory");
  rel=malloc(24*65536); if(!rel) FAIL("not enough free memory");
  for(uint64_t at=0;at<rn;){uint64_t n=rn-at;if(n>24*65536)n=24*65536;if(rd(&S,rfo+at,rel,n)){if(mem)break;FAIL("couldn't read the relocation list");}
    for(uint64_t k=0;k+24<=n;k+=24){uint64_t w=r64(rel+k),i=r64(rel+k+8),v=r64(rel+k+16); if((uint32_t)i==8&&w>=wlo&&w<whi&&!(w&7)&&v&&v<tn)ptr[(w-wlo)/8]=v;} at+=n;}
  /* a few pointers the running game must agree with, so a different version is refused */
  for(uint64_t i=cells/7;i<cells&&o->nck<8;i++) if(ptr[i]){o->ck_at[o->nck]=wlo+i*8;o->ck_to[o->nck++]=ptr[i];i+=cells/11;}
  o->text=tn;
  if(mem&&!o->nck){ uint8_t*q=(uint8_t*)rel; for(int l=0;l<nload;l++)if(ld[l].fl&2)for(uint64_t at=0;at<ld[l].fs;){uint64_t n=ld[l].fs-at;if(n>24*65536)n=24*65536; if(!rd(&S,ld[l].va+at,q,n))for(uint64_t k=0;k+8<=n;k+=8){uint64_t v=r64(q+k)-mem_base;if(v&&v<tn)ptr[(ld[l].va+at+k-wlo)/8]=v;} at+=n;}      /* its own list is gone: the pointers themselves are still there */
    for(uint64_t i=cells/7;i<cells&&o->nck<8;i++) if(ptr[i]){o->ck_at[o->nck]=wlo+i*8;o->ck_to[o->nck++]=ptr[i];i+=cells/11;} }
  if(!o->nck) FAIL("eboot.bin has nothing to recognise it by"); rc=0;
  /* 1. object list and names: count what the code itself does */
  if(vinit(&A,1<<18)||vinit(&N,1<<16)||vinit(&F,1<<20)) FAIL("not enough free memory");
  for(uint64_t i=0;i+64<tn;i++){
    const uint8_t*p=text+i;
    if((p[0]==0x48||p[0]==0x4C)&&(p[2]&0xC7)==5){
      uint64_t g=i+7+(int64_t)(int32_t)r32(p+3);
      if(p[1]==0x8B&&g>=wlo&&g<whi&&!(g&7)){            /* load list; chunk=list[i>>16]; item=chunk+i*size */
        int hit=0,st=0;
        for(int k=7;k<44;k++){const uint8_t*w=p+k;
          if(!hit&&(w[0]&0xF8)==0x48&&w[1]==0x8B&&(w[2]&0xC7)==4&&w[3]>=0xC0) hit=1;
          if(!st&&(w[0]&0xF8)==0x48&&w[1]==0x8D&&(w[2]&7)==4&&w[2]<0xC0){int b=w[3]&7,x=(w[3]>>3)&7,sc=w[3]>>6; if(b==x){ if(sc==2)st=20; else if(sc==1)st=24; }}
          if(!st&&(w[0]&0xF8)==0x48&&w[1]==0xC1&&(w[2]&0xF8)==0xE0&&w[3]==5)st=32; }
        if(hit&&st) vote(&A,g<<8|st);
      } else if(p[1]==0x8D&&g>=wlo&&g+0x40<whi&&!(g&7)&&list_by_ref(p,&(int){0})){   /* newer engines keep the whole list object's address and read count and list from it */
        int st=0; if(list_by_ref(p,&st)) vote(&A,(g+0x10)<<8|st);
      } else if(p[1]==0x8D&&g>=wlo&&g<whi&&i>=16){      /* block=pool[id>>16]; then a 16-bit header */
        const uint8_t*w=p-16; int d=0,sh=0,z=0;
        for(int k=0;k<60;k++){
          if(!d&&(w[k]&0xF8)==0x48&&w[k+1]==0x8B&&(w[k+2]&0xC7)==0x44&&w[k+3]>=0xC0&&w[k+4]<0x80)d=w[k+4]+1;
          if(w[k]==0xC1&&(w[k+1]&0xF8)==0xE8&&w[k+2]==0x10)sh=1;
          if(w[k]==0x0F&&w[k+1]==0xB7)z=1; }
        if(d&&sh&&z) vote(&N,g<<8|(d-1));
      }
    }
    if(p[0]==0x48&&p[1]==0x85&&p[2]==0xFF&&p[3]==0x74&&p[4]==5&&p[5]==0xE8){uint64_t g=i+10+(int64_t)(int32_t)r32(p+6); if(g<tn)vote(&F,g);}
  }
  tally a,b; top2(&A,&a,&b); o->items=a.key>>8;o->stride=a.key&255;o->items_v=a.n;o->items_v2=b.n;
  top2(&N,&a,&b); o->names=a.key>>8;o->nblk=a.key&255;o->names_v=a.n;o->names_v2=b.n;
  top2(&F,&a,&b); o->fmem_free=a.key;o->free_v=a.n;o->free_v2=b.n;
  int li=!(o->items_v<40||o->items_v<o->items_v2*3),ln=!(o->names_v<4||o->names_v<o->names_v2*3);
  if(mem&&!(li&&ln)){ if(!li)o->items=o->stride=0; if(!ln)o->names=0; ue_live(mem,u,mem_base,wlo,whi,o); }
  if(o->items_v<40||o->items_v<o->items_v2*3) FAIL("this doesn't look like an Unreal Engine game");
  if(o->names_v<4||o->names_v<o->names_v2*3) FAIL("Unreal's name table wasn't clear in this game");

  /* 2. the event dispatcher: the one virtual nearly every object class shares */
  if(vinit(&P,1<<18)) FAIL("not enough free memory");
  int ntab=0; for(uint64_t i=0;i<cells;){ if(!ptr[i]){i++;continue;} uint64_t j=i;while(j<cells&&ptr[j])j++;
    if(j-i>=70){ntab++;for(uint64_t k=40;k<j-i&&k<140;k++)vote(&P,ptr[i+k]<<8|k);} i=j; }
  int best=0,fl,fn;
  for(int i=0;i<P.cap;i++){tally*t=&P.t[i]; if(t->n>best&&t->n*10>ntab&&looks_dispatch(text,tn,t->key>>8,&fl,&fn)){best=t->n;o->pe_slot=t->key&255;o->fflags=fl;o->func=fn;o->pe_v=best;}}
  if(!best) FAIL("Unreal's event dispatcher wasn't found in this game");
  o->unreal=1;

done:
  if(fd>=0) close(fd);
  free(text);free(dyn);free(rel);free(ptr);free(A.t);free(N.t);free(F.t);free(P.t); return rc;
}
int ue_profile_write(const char*path,const ue_profile*p){
  FILE*f=fopen(path,"w"); if(!f)return -1;
  fprintf(f,"madhouse-ue 3\nunreal %d\ntext %llx\nitems %llx\nstride %d\nnames %llx\nnblk %d\nobjat %d\nfree %llx\npe %d\nfflags %d\nfunc %d\n",p->unreal,(unsigned long long)p->text,(unsigned long long)p->items,p->stride,(unsigned long long)p->names,p->nblk,p->obj_at,(unsigned long long)p->fmem_free,p->pe_slot,p->fflags,p->func);
  for(int i=0;i<p->nck;i++)fprintf(f,"check %llx %llx\n",(unsigned long long)p->ck_at[i],(unsigned long long)p->ck_to[i]);
  for(int i=0;i<GOT_N;i++)if(p->got[i])fprintf(f,"got %d %llx\n",i,(unsigned long long)p->got[i]);
  return fclose(f);
}
int ue_profile_parse(const char*t,ue_profile*p){
  memset(p,0,sizeof*p); if(strncmp(t,"madhouse-ue 3\n",14))return -1;
  for(const char*l=t;l&&*l;l=strchr(l,'\n'),l=l?l+1:0){unsigned long long a,b;int d;
    if(sscanf(l,"text %llx",&a)==1)p->text=a; else if(sscanf(l,"unreal %d",&d)==1)p->unreal=d; else if(sscanf(l,"got %d %llx",&d,&a)==2){if(d>=0&&d<GOT_N)p->got[d]=a;} else if(sscanf(l,"items %llx",&a)==1)p->items=a; else if(sscanf(l,"stride %d",&d)==1)p->stride=d; else if(sscanf(l,"objat %d",&d)==1)p->obj_at=d==8?8:0;
    else if(sscanf(l,"names %llx",&a)==1)p->names=a; else if(sscanf(l,"nblk %d",&d)==1)p->nblk=d; else if(sscanf(l,"free %llx",&a)==1)p->fmem_free=a;
    else if(sscanf(l,"pe %d",&d)==1)p->pe_slot=d; else if(sscanf(l,"fflags %d",&d)==1)p->fflags=d; else if(sscanf(l,"func %d",&d)==1)p->func=d;
    else if(sscanf(l,"check %llx %llx",&a,&b)==2&&p->nck<8){p->ck_at[p->nck]=a;p->ck_to[p->nck++]=b;}}
  return p->nck&&p->text&&(!p->unreal||(p->items&&p->names&&p->stride&&p->pe_slot&&p->func))?0:-1;
}
#ifdef UEFIND_MAIN
int main(int c,char**v){ue_profile p;char e[200];if(ue_find(v[1],&p,e,sizeof e)){printf("no: %s\n",e);return 1;} if(!p.unreal)printf("not unreal: %s\n",e);
 printf("votes items %d/%d names %d/%d free %d/%d dispatcher %d\n",p.items_v,p.items_v2,p.names_v,p.names_v2,p.free_v,p.free_v2,p.pe_v);ue_profile_write("/dev/stdout",&p);return 0;}
#endif
