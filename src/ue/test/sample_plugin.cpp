typedef unsigned u32; extern "C" { __declspec(dllimport) int __stdcall GetPrivateProfileIntA(const char*,const char*,int,const char*); __declspec(dllimport) short __stdcall GetAsyncKeyState(int); __declspec(dllimport) void* __cdecl malloc(u32); __declspec(dllimport) int __cdecl sprintf(char*,const char*,...); __declspec(dllimport) double __cdecl sin(double); int _fltused=1; }
void* __cdecl operator new(u32 n){return malloc(n);} void __cdecl operator delete(void*){} void __cdecl operator delete(void*,u32){}
class __declspec(dllimport) ScriptThread { public: ScriptThread(); virtual void Z0(){} virtual void RunScript(); virtual void Z2(){} virtual void Z3(){} virtual ~ScriptThread(); protected: void Wait(u32); bool IsThreadAlive(); int pad[80]; };
struct NativeThread; struct HINSTANCE__;
class __declspec(dllimport) ScriptHookManager { public: static void RegisterThread(ScriptThread*); static void RegisterThread(ScriptThread*,HINSTANCE__*); };
class __declspec(dllimport) Game { public: static void* GetNativeAddress(const char*); };
struct Ctx { void*ret; u32 n; void*args; u32 nd; u32 more[40]; };
template<class R> struct Inv { static R go(const char*name,int n,const u32*a){ static u32 stk[16]; Ctx c{}; for(int i=0;i<n;i++)stk[i]=a[i]; c.ret=stk;c.args=stk;c.n=n; typedef void(__cdecl*F)(Ctx*); F f=(F)Game::GetNativeAddress(name); if(f)f(&c); return *(R*)stk; } };
static u32 f2u(float f){union{float f;u32 u;}x;x.f=f;return x.u;}
struct My : public ScriptThread { int hp; float t; My(){hp=GetPrivateProfileIntA("Main","Health",100,"C:\\GTAIV\\plugins\\s.ini");t=0;}
  virtual void RunScript(){ while(IsThreadAlive()){ u32 z=0; int pl=Inv<int>::go("GET_PLAYER_ID",0,&z); int ped=0; u32 a[4]={(u32)pl,(u32)&ped}; Inv<int>::go("GET_PLAYER_CHAR",2,a); float x=0,y=0,h=0; u32 b[4]={(u32)ped,(u32)&x,(u32)&y,(u32)&h}; Inv<int>::go("GET_CHAR_COORDINATES",4,b); t+=0.25f; float up=(float)(sin(t)*2.0+h); u32 q[2]={(u32)ped,(u32)hp}; Inv<int>::go("SET_CHAR_HEALTH",2,q);
      if(GetAsyncKeyState(0x74)&0x8000){ u32 s[5]={(u32)ped,f2u(x),f2u(y),f2u(up),1}; Inv<int>::go("SET_CHAR_COORDINATES",4,s); char m[80]; sprintf(m,"at %.2f %.2f, %d%%",(double)x,(double)up,hp); u32 r[4]={(u32)"STRING",(u32)m,2000,1}; Inv<int>::go("PRINT_STRING_WITH_LITERAL_STRING_NOW",4,r); Wait(500); } Wait(0); } } virtual ~My(){} };
extern "C" int __stdcall DllMain(HINSTANCE__*h,u32 why,void*){ if(why==1)ScriptHookManager::RegisterThread(new My,h); return 1; }
