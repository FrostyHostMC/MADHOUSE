// a mod that takes the place of a script function by writing its own address into it, both ways compilers write that
typedef unsigned char u8; typedef unsigned int u32; typedef unsigned long long u64;
extern "C" { __declspec(dllimport) int printf(const char*,...); __declspec(dllimport) void*GetModuleHandleA(const char*); __declspec(dllimport) void Sleep(u32); __declspec(dllimport) void*CreateThread(void*,u64,void*,void*,u32,u32*); int _fltused=1; __declspec(dllimport) int memcmp(const void*,const void*,u64); long long _InterlockedExchange64(long long volatile*,long long); }
#pragma intrinsic(_InterlockedExchange64)
typedef void (*nat)(void*,void*,int*); static nat was; static void __declspec(noinline) mine(void*c,void*f,int*r){ was(c,f,r); printf("mine ran, the game's own said %d\n",*r); *r+=1; }
static u32 __stdcall run(void*){ u8*B=(u8*)GetModuleHandleA(0),*N=B+0x101000; u8**objs; int num=0; u8*q=B+0x100010; objs=*(u8***)q; num=*(int*)(q+0x14); u8*blk=*(u8**)(N+16),*fn=0; for(int i=0;i<num;i++){ u8*o=*(u8**)(objs[0]+i*24); if(!memcmp(blk+*(u32*)(o+0x18)*2+2,"SetFOV",6))fn=o; } printf("first table %d\n",(int)((*(u64**)*(u8**)objs[0])[5]-(u64)B==0x80000));
  if(!fn){ printf("no function\n"); return 0; } if(MODE){ was=(nat)_InterlockedExchange64((long long*)(fn+0xd8),(long long)mine); } else { was=*(nat*)(fn+0xd8); *(nat*)(fn+0xd8)=mine; } printf("swapped\n"); return 0; }
extern "C" int DllMain(void*,u32 why,void*){ if(why==1)CreateThread(0,0,(void*)run,0,0,0); return 1; }
