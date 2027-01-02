import word
import re; VER=re.search(r'MH_VERSION "([^"]+)',open('main.c').read()).group(1)
s=open('index.src.html').read().replace('@CSS@',open('style.css').read()).replace('@SCREEN@',open('screen.js').read()).replace('@KEYSAY@',open('keysay.js').read()).replace('@V@','?'+VER).replace('@MARK@',word.MARK).replace('@WM@',word.svg()).replace('@WMR@',word.svg()); open('index.html','w').write(s)
A={'link_elf':'link/mhlink.elf.xz','pads_elf':'pads/madds4.elf.xz','page_html':'index.html','icon_png':'icon0.png','notify_png':'notify.png','font':'font.woff2','head':'head.woff2','hero':'hero.png','home_b':'home_b.png','home_f':'home_f.png','cover_b':'cover_b.png','cover_f':'cover_f.png','cyl':'cyl.png','cut':'cut.png','tick':'tick.wav','spin':'spin.wav','shot':'shot.wav','open':'open.wav','lofi1':'lofi1.m4a','lofi2':'lofi2.m4a','lofi3':'lofi3.m4a','tick_m4a':'tick.m4a','tick_mp4':'tick.mp4','spin_m4a':'spin.m4a','spin_mp4':'spin.mp4','shot_m4a':'shot.m4a','shot_mp4':'shot.mp4','open_m4a':'open.m4a','open_mp4':'open.mp4','pic0':'pic0.dds.xz','pic1':'pic1.dds.xz','ue_elf':'ue/madhouse-ue.elf','gta4_dll':'ue/gta4.dll.xz','cpplib':'ue/pe/lib/cpplib.xz'}
o='#pragma once\n#define INC(n, f) __asm__(".section .rodata\\n.balign 16\\n.globl a_" #n "\\na_" #n ":\\n.incbin \\"" f "\\"\\n.byte 0\\n.text\\n"); extern const unsigned char a_##n[];\n'
import os
for n,f in A.items(): o+='INC(%s, "%s")\n#define %s_len %d\n'%(n,f,n,os.path.getsize(f))
open('assets.h','w').write(o)
