#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>
#include <stdexcept>
#include "MinHook.h"
#include "addr.h"
static unsigned char*B; struct ped; struct pedv{int(*hp)(ped*);void(*hurt)(ped*,float,int);const char*(*name)(ped*);float(*mix)(ped*,int,float,int,float);}; struct ped{const pedv*v;int health;float armor;char nm[16];};
typedef int(*add_t)(int,const char*); typedef void(*hurt_t)(ped*,float,int); typedef double(*many_t)(int,double,int,float,int,int,int,int,int); static add_t o_add; static hurt_t o_hurt; static many_t o_many; static int mult; static float scale; static thread_local int tls_n=41; static int seen;
static int my_add(int a,const char*w){ seen++; return o_add(a*mult,w); }
static void my_hurt(ped*p,float d,int b){ tls_n++; o_hurt(p,d*scale,b); }
static double my_many(int a,double b,int c,float d,int e,int f,int g,int h,int i){ return o_many(a+100,b,c,d,e,f,g,h,i)+0.5; }
static int my_cb(int a,float s){ return a*1000+(int)(s*100); }
static unsigned char*scan(const char*pat){ int b[64],n=0; for(const char*c=pat;*c;){ if(*c==' '){c++;continue;} if(*c=='?'){b[n++]=-1;c++;continue;} b[n++]=strtol(c,(char**)&c,16);} IMAGE_NT_HEADERS*nt=(IMAGE_NT_HEADERS*)(B+((IMAGE_DOS_HEADER*)B)->e_lfanew); IMAGE_SECTION_HEADER*s=IMAGE_FIRST_SECTION(nt); for(int k=0;k<nt->FileHeader.NumberOfSections;k++,s++){ if(!(s->Characteristics&IMAGE_SCN_MEM_EXECUTE))continue; unsigned char*p=B+s->VirtualAddress,*e=p+s->Misc.VirtualSize-n; for(;p<e;p++){int i=0;while(i<n&&(b[i]<0||p[i]==b[i]))i++;if(i==n)return p;} } return 0; }
__attribute__((noinline)) static int thrower(int n){ std::vector<int> v(10,n); if(v[3]==7) throw std::runtime_error("seven"); return v[2]; }
static FILE*lg; static HANDLE ev;
static DWORD WINAPI side(void*p){ tls_n+=5; Sleep(20); fprintf(lg,"side thread tls %d arg %d\n",tls_n,(int)(size_t)p); SetEvent(ev); return 77; }
static DWORD WINAPI run(void*){
  char ini[MAX_PATH]; HMODULE me; GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|2,(LPCSTR)&run,&me); GetModuleFileNameA(me,ini,sizeof ini); strcpy(strrchr(ini,'.'),".ini"); mult=GetPrivateProfileIntA("Money","Multiplier",1,ini); char t[32]; GetPrivateProfileStringA("Damage","Scale","1",t,32,ini); scale=(float)atof(t);
  strcpy(strrchr(ini,'.'),".log"); lg=fopen(ini,"w"); fprintf(lg,"start %s mult %d scale %.2f %5d|%-5s|%05.1f|%llx\n",ini,mult,scale,42,"ab",3.14159,0x123456789abcULL);
  B=(unsigned char*)GetModuleHandleA(0); unsigned char*a=scan(P_ADD); fprintf(lg,"scan add_money %s\n",a==B+A_ADD?"right":a?"wrong":"none");
  int e1=MH_Initialize(), e2=MH_CreateHook(a?a:B+A_ADD,(void*)my_add,(void**)&o_add), e3=MH_CreateHook(B+A_HURT,(void*)my_hurt,(void**)&o_hurt), e4=MH_CreateHook(B+A_MANY,(void*)my_many,(void**)&o_many), e5=MH_EnableHook(MH_ALL_HOOKS); fprintf(lg,"hooks %d %d %d %d %d\n",e1,e2,e3,e4,e5);
  ped*p=((ped*(*)(void))(B+A_PLAYER))(); fprintf(lg,"player health %d name %s\n",p->health,p->nm); fprintf(lg,"virtual hp %d name %s mix %.3f\n",p->v->hp(p),p->v->name(p),p->v->mix(p,3,1.5f,4,2.25f));
  int*money=(int*)(B+A_MONEY); int was=*money; *money=1000; *money+=was; float*sp=(float*)(B+A_SPEED); fprintf(lg,"money %d then %d speed %.2f\n",was,*money,*sp); ((void(*)(float))(B+A_SETSP))(2.0f); fprintf(lg,"speed now %.2f\n",*sp);
  int r=((int(*)(int(*)(int,float),const char*))(B+A_REG))(my_cb,"my_plugin_script"); fprintf(lg,"registered %d\n",r);
  try{ thrower(5); thrower(7); fprintf(lg,"not thrown\n"); }catch(const std::exception&x){ fprintf(lg,"caught %s\n",x.what()); }
  std::string s="C++ "; for(int i=0;i<30;i++)s+=std::to_string(i); fprintf(lg,"%s\n",s.c_str()); ev=CreateEventA(0,0,0,0); HANDLE h=CreateThread(0,0,side,(void*)9,0,0); DWORD w=WaitForSingleObject(ev,2000),c=0; WaitForSingleObject(h,2000); GetExitCodeThread(h,&c); fprintf(lg,"event %lu exit %lu mine %d\n",w,c,tls_n);
  WritePrivateProfileStringA("Money","Seen","yes",(std::string(ini,strrchr(ini,'.')-ini)+".ini").c_str()); fclose(lg); return 0; }
BOOL WINAPI DllMain(HINSTANCE h,DWORD r,LPVOID){ if(r==1) CreateThread(0,0,run,0,0,0); return TRUE; }
