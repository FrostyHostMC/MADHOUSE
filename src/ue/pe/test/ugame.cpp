// a small engine laid out like Unreal: objects, names, a world, an engine object, events
#include <stdint.h>
#include <new>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#define API extern "C" __attribute__((visibility("default"),noinline))
struct UObject; struct Item{ UObject*o; int fl,cl,ser,pad; };
struct Arr{ int first,last,maxd; bool open; Item**objs; Item*pre; int max,num,mxc,nc; }; 
Arr GUObjectArray; struct Pool{ uint64_t lock; int cur; int curb; uint8_t*blocks[64]; }; alignas(16) Pool NamePool; static int npos=0;
static uint32_t mkname(const char*s){ if(!NamePool.blocks[0])NamePool.blocks[0]=(uint8_t*)calloc(1,131072*2); uint32_t id=npos; uint8_t*e=NamePool.blocks[0]+id*2; uint16_t h=strlen(s)<<6; memcpy(e,&h,2); memcpy(e+2,s,strlen(s)); npos+=(2+strlen(s)+1)/2; return id; }
int g_events; char g_last[64]; float g_fov=90; int g_num,g_freed;
API void eng_free(void*p){ g_freed++; free(p); }
struct UObject{ int flags=0,idx=0; UObject*cls=0; uint32_t name=0,num=0; UObject*outer=0; virtual ~UObject(); virtual int a(){return 1;} virtual int b(int x){return x+2;} virtual float fov(float add){ return g_fov+add; } virtual int c(){return 4;} virtual void ProcessEvent(UObject*fn,void*parms); virtual int d(){return 77;} void operator delete(void*p){eng_free(p);} };
UObject::~UObject(){ g_num--; if(g_num==-5)puts("x"); } 
void UObject::ProcessEvent(UObject*fn,void*parms){ g_events++; const uint8_t*e=NamePool.blocks[0]+fn->name*2; int n=*(uint16_t*)e>>6; memcpy(g_last,e+2,n); g_last[n]=0; if(!strcmp(g_last,"SetFOV"))g_fov=*(float*)parms; }
UObject*GEngine,*GWorld;
static int g_nat; API void exec_native(void*ctx,void*fr,int*res){ g_nat+=1; *res=ctx&&fr==(void*)0x77?7:-1; }
static UObject*add(uint32_t n,UObject*c,int num=0){ UObject*o=new(calloc(1,0x200)) UObject; *(void**)((char*)o+0xd8)=(void*)exec_native; o->name=n;o->num=num;o->cls=c;o->idx=GUObjectArray.num; int i=GUObjectArray.num++; GUObjectArray.objs[i>>16][i&0xffff].o=o; return o; }
API void u_init(void){ GUObjectArray.objs=(Item**)calloc(8,8); GUObjectArray.objs[0]=(Item*)calloc(65536,sizeof(Item)); GUObjectArray.max=65536*33; GUObjectArray.mxc=33; GUObjectArray.nc=1; mkname("None"); mkname("ByteProperty"); UObject*cc=add(mkname("Class"),0); cc->cls=cc; UObject*fc=add(mkname("Function"),cc),*wc=add(mkname("World"),cc),*ec=add(mkname("GameEngine"),cc),*pc=add(mkname("PlayerCameraManager"),cc); uint32_t un=mkname("Thing"); for(int i=0;i<6000;i++)add(un,pc,i+1); GWorld=add(mkname("L_Start"),wc); GEngine=add(mkname("GameEngine_0"),ec); add(mkname("SetFOV"),fc); add(mkname("Camera"),pc); }
API void u_info(uint64_t*o){ o[0]=(uint64_t)&GUObjectArray.objs; o[1]=(uint64_t)&NamePool; o[2]=(uint64_t)&eng_free; } API float u_fov(){return g_fov;} API int u_ev(){return g_events;} API void u_ping(){ UObject*o=GUObjectArray.objs[0][5].o; o->ProcessEvent(GEngine,0); }

/* what the engine does with a script function: straight through its pointer */
API int u_native(void){ UObject*f=0; for(int i=0;i<GUObjectArray.num;i++){ UObject*o=GUObjectArray.objs[0][i].o; const uint8_t*e=NamePool.blocks[0]+o->name*2; if(!memcmp(e+2,"SetFOV",6))f=o; } int r=0; (*(void(**)(void*,void*,int*))((char*)f+0xd8))(f,(void*)0x77,&r); return r*100+g_nat; }
