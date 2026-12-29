import word,cyl
s=open('index.src.html').read().replace('@MARK@',word.MARK).replace('@WM@',word.svg()).replace('@WMR@',word.svg()).replace('@CYL@',cyl.BODY).replace('@RIM@',cyl.RIM); open('index.html','w').write(s)
A={'page_html':'index.html','icon_png':'icon0.png','font':'font.woff2','hero':'hero.jpg','card1':'card1.jpg','card2':'card2.jpg','cover':'cover.jpg','home':'home.jpg','cut':'cut.png','tick':'tick.wav','spin':'spin.wav','shot':'shot.wav','open':'open.wav','pic0':'pic0.dds.xz','ue_elf':'ue/madhouse-ue.elf'}
o='#pragma once\n#define INC(n, f) __asm__(".section .rodata\\n.balign 16\\n.globl a_" #n "\\na_" #n ":\\n.incbin \\"" f "\\"\\n.byte 0\\n.text\\n"); extern const unsigned char a_##n[];\n'
import os
for n,f in A.items(): o+='INC(%s, "%s")\n#define %s_len %d\n'%(n,f,n,os.path.getsize(f))
open('assets.h','w').write(o)
