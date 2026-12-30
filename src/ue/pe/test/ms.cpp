// the way Visual Studio lays out exceptions: C++ tables and C ones
typedef unsigned long DWORD; typedef unsigned long long u64;
extern "C" { __declspec(dllimport) int printf(const char*,...); __declspec(dllimport) void Sleep(DWORD); __declspec(dllimport) void*GetModuleHandleA(const char*); int _fltused=1; void __CxxFrameHandler3(); void __C_specific_handler(); }
extern "C" { void*tivt[4]; }
void operator delete(void*) noexcept {} void operator delete(void*,u64) noexcept {}
struct Tr{ const char*n; Tr(const char*x):n(x){ printf("make %s\n",n);} ~Tr(){ printf("drop %s\n",n);} };
struct Err{ int c; Err(int x):c(x){} virtual int code()const{return c;} }; struct Sub:Err{ Sub(int x):Err(x){} int code()const override{return c*2;} };
__declspec(noinline) void lvl2(int k){ Tr t("inner"); if(k==1)throw 5; if(k==2)throw Sub(21); if(k==3){volatile int*p=0;*p=1;} printf("no throw\n"); }
__declspec(noinline) int lvl1(int k){ Tr t("outer"); try{ Tr m("middle"); lvl2(k); }catch(const Err&e){ printf("caught err %d\n",e.code()); try{ throw; }catch(Sub&s){ printf("again %d\n",s.c); } return 2; }catch(int v){ printf("caught int %d\n",v); return 1; } return 0; }
__declspec(noinline) int bad(volatile int*p){ __try{ *p=7; return 1; }__except(1){ printf("access stopped\n"); return -1; } }
__declspec(noinline) int fin(volatile int*p){ int r=0; __try{ __try{ *p=7; }__finally{ printf("finally\n"); r=5; } }__except(1){ r+=10; } return r; }
volatile int*volatile nil=0;
extern "C" int DllMain(void*h,DWORD why,void*){ if(why==1){ printf("r %d\n",lvl1(0)); printf("r %d\n",lvl1(1)); printf("r %d\n",lvl1(2)); printf("bad %d\n",bad(nil)); printf("fin %d\n",fin(nil)); int ok=0; printf("fine %d %d\n",bad(&ok),ok); typedef int(*gp)(int); } return 1; }
