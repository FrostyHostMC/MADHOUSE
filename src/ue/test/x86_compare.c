#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef uint64_t u64;typedef int8_t i8;typedef int16_t i16;
#include "../x86cpu.h"
void init(u8*m,u32 z){GM=m;GZ=z;} int csize(){return sizeof(cpu);}
int go(u32*r,u32*fl,u8*x,double*st,u32 ip,int n,char*why){ static cpu c; jmp_buf j; memset(&c,0,sizeof c); memcpy(c.r,r,32);c.fl=*fl;memcpy(c.x,x,128);c.fcw=0x37F;c.mxcsr=0x1F80;c.ip=ip; for(int i=0;i<8;i++)c.st[i]=st[i]; g_jb=&j; int bad=setjmp(j); if(!bad)for(int i=0;i<n;i++)step1(&c); strcpy(why,g_why); memcpy(r,c.r,32);*fl=c.fl;memcpy(x,c.x,128); for(int i=0;i<8;i++)st[i]=(double)c.st[i]; return bad?-1:(int)c.ip; }
