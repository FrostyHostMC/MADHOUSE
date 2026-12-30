// a small engine laid out like Unreal: objects, names, a world, an engine object, events
#include <stdint.h>
#include <new>
#include <initializer_list>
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
API void u_init(void){ GUObjectArray.objs=(Item**)calloc(8,8); GUObjectArray.objs[0]=(Item*)calloc(65536,sizeof(Item)); GUObjectArray.max=65536*33; GUObjectArray.mxc=33; GUObjectArray.nc=1; mkname("None"); mkname("ByteProperty"); UObject*p0=add(mkname("/Script/CoreUObject"),0); UObject*cc=add(mkname("Class"),0); cc->cls=cc; p0->cls=cc; UObject*fc=add(mkname("Function"),cc),*wc=add(mkname("World"),cc),*ec=add(mkname("GameEngine"),cc),*pc=add(mkname("PlayerCameraManager"),cc); uint32_t un=mkname("Thing"); for(int i=0;i<6000;i++)add(un,pc,i+1); GWorld=add(mkname("L_Start"),wc); GEngine=add(mkname("GameEngine_0"),ec); add(mkname("SetFOV"),fc); add(mkname("Camera"),pc); }
/* a fuller engine, for plugins that learn the layout themselves: classes with parents, members and default objects */
#define AT(o,x,T) (*(T*)((char*)(o)+(x)))
struct FCls{ uint32_t id,num; }; static char*prop(const char*type,const char*n,int off,int sz,char*next){ char*p=(char*)calloc(1,0x100); FCls*c=(FCls*)calloc(1,0x80); c->id=mkname(type); AT(p,0,void*)=(void*)&g_events; AT(p,8,void*)=c; AT(p,0x18,char*)=next; AT(p,0x20,uint32_t)=mkname(n); AT(p,0x30,int)=1; AT(p,0x34,int)=sz; AT(p,0x44,int)=off; return p; }
struct Canvas; int g_rend; static UObject*g_cls,*g_fc,*g_ss,*g_pkg; 
struct Viewport:UObject{ virtual int v1(){return 41;} virtual int v2(int x){return x^3;} virtual void PostRender(UObject*c); virtual int v3(){return 43;} };
extern "C" __attribute__((visibility("default"))) const char16_t*volatile g_msg; const char16_t*volatile g_msg; void Viewport::PostRender(UObject*c){ g_rend++; if(g_rend>1000000) g_msg=u"LoadingMessage"; }
struct Manager:UObject{ virtual int m1(){return 51;} virtual void Modify(float d,void*pov){ g_rend+=(int)d; } };
static UObject*g_view;
template<class T>static UObject*mk(const char*n,UObject*c,UObject*outer){ UObject*o=new(calloc(1,0x400)) T; o->name=mkname(n); o->cls=c; o->outer=outer; o->idx=GUObjectArray.num; int i=GUObjectArray.num++; GUObjectArray.objs[0][i].o=o; return o; }
template<class T>static UObject*cls(const char*n,UObject*sup,int size,char*props,UObject*meta=0){ UObject*k=mk<UObject>(n,meta?meta:g_cls,g_pkg); AT(k,0x40,UObject*)=sup; AT(k,0x50,char*)=props; AT(k,0x58,int)=size; AT(k,0x5c,int)=8; if(!meta){ char b[99]; snprintf(b,99,"Default__%s",n); AT(k,0x110,UObject*)=mk<T>(b,k,g_pkg); AT(AT(k,0x110,UObject*),8,int)=0x10; } return k; }
static UObject*fun(const char*n,UObject*own,char*props,int size,int flags){ UObject*f=mk<UObject>(n,g_fc,own); AT(f,0x50,char*)=props; AT(f,0x58,int)=size; AT(f,0xb0,int)=flags; AT(f,0xd8,void*)=(void*)exec_native; AT(f,0x28,UObject*)=AT(own,0x48,UObject*); AT(own,0x48,UObject*)=f; return f; }
API void u_more(void){ for(int i=0;i<GUObjectArray.num;i++){ const uint8_t*e=NamePool.blocks[0]+GUObjectArray.objs[0][i].o->name*2; int n=*(uint16_t*)e>>6; if(n==5&&!memcmp(e+2,"Class",5)&&!g_cls)g_cls=GUObjectArray.objs[0][i].o; if(n==8&&!memcmp(e+2,"Function",8)&&!g_fc)g_fc=GUObjectArray.objs[0][i].o; }
 g_pkg=mk<UObject>("/Script/Engine",g_cls,0); UObject*ob=cls<UObject>("Object",0,0x28,0),*fi=cls<UObject>("Field",ob,0x30,0),*st=cls<UObject>("Struct",fi,0xb0,0); AT(g_fc,0x40,UObject*)=st; AT(g_fc,0x58,int)=0xe0; AT(g_cls,0x40,UObject*)=st; AT(g_cls,0x58,int)=0x230; g_ss=cls<UObject>("ScriptStruct",st,0xc0,0);
 cls<UObject>("Vector",0,24,prop("DoubleProperty","X",0,8,prop("DoubleProperty","Y",8,8,prop("DoubleProperty","Z",16,8,0))),g_ss);
 UObject*ac=cls<UObject>("Actor",ob,0x290,prop("StructProperty","PrimaryActorTick",0x28,0x30,prop("BoolProperty","bNetTemporary",0x58,1,prop("ObjectProperty","Owner",0x150,8,prop("ObjectProperty","Instigator",0x158,8,0))))),*cv=cls<UObject>("Canvas",ob,0x370,prop("FloatProperty","OrgX",0x28,4,prop("FloatProperty","OrgY",0x2c,4,prop("FloatProperty","ClipX",0x30,4,0))));
 for(const char*n:{"ActorComponent","Pawn","Controller","CameraActor"}) if(!strcmp(n,"PlayerCameraManager"))cls<Manager>(n,ac,0x2800,prop("ObjectProperty","PCOwner",0x2a0,8,0)); else cls<UObject>(n,ac,0x2a0,0);
 fun("GetOwner",ac,prop("ObjectProperty","ReturnValue",0,8,0),8,0x54020401); fun("K2_DestroyActor",ac,0,0,0x04020401); fun("K2_DrawTexture",cv,prop("ObjectProperty","RenderTexture",0,8,prop("StructProperty","ScreenPosition",8,16,0)),0x60,0x04020400);
 UObject*vc=cls<Viewport>("GameViewportClient",ob,0x3b0,prop("ObjectProperty","World",0x78,8,prop("ObjectProperty","GameInstance",0x80,8,0))),*en=cls<UObject>("Engine",ob,0x1000,prop("ObjectProperty","GameViewport",0xb0,8,0)); UObject*ge=0; for(int i=0;i<GUObjectArray.num;i++){ UObject*o=GUObjectArray.objs[0][i].o; const uint8_t*e=NamePool.blocks[0]+o->name*2; if(*(uint16_t*)e>>6==10&&!memcmp(e+2,"GameEngine",10)&&o->cls==g_cls)ge=o; }
 AT(ge,0x40,UObject*)=en; AT(ge,0x58,int)=0x1050; g_view=mk<Viewport>("GameViewportClient_0",vc,GEngine); AT(GEngine,0xb0,UObject*)=g_view; AT(g_view,0x80,UObject*)=0; }
API int u_draw(void){ int a=g_rend; if(g_view)((Viewport*)g_view)->PostRender(GEngine); return g_rend-a; }
API void u_info(uint64_t*o){ o[0]=(uint64_t)&GUObjectArray.objs; o[1]=(uint64_t)&NamePool; o[2]=(uint64_t)&eng_free; } API float u_fov(){return g_fov;} API int u_ev(){return g_events;} API void u_ping(){ UObject*o=GUObjectArray.objs[0][5].o; o->ProcessEvent(GEngine,0); }

/* what the engine does with a script function: straight through its pointer */
API int u_native(void){ UObject*f=0; for(int i=0;i<GUObjectArray.num;i++){ UObject*o=GUObjectArray.objs[0][i].o; const uint8_t*e=NamePool.blocks[0]+o->name*2; if(!memcmp(e+2,"SetFOV",6))f=o; } int r=0; (*(void(**)(void*,void*,int*))((char*)f+0xd8))(f,(void*)0x77,&r); return r*100+g_nat; }
