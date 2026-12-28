# Compiles the shader for the PS5's GPU (gfx1013) and writes gfx_shader.h
import subprocess,os,struct,re,sys
B='/usr/lib/llvm-18/bin/'; H=os.path.dirname(os.path.abspath(__file__)); T='/tmp/mhgpu/'; os.makedirs(T,exist_ok=True)
def r(*a): subprocess.run(a,check=True)
r(B+'clang' if os.path.exists(B+'clang') else 'clang','-x','cl','-cl-std=CL2.0','-target','amdgcn-mesa-mesa3d','-mcpu=gfx1013','-nogpulib','-O2','-ffp-contract=fast','-fno-math-errno','-fno-signed-zeros','-ffinite-math-only','-Xclang','-disable-llvm-passes','-emit-llvm','-c',H+'/shade.cl','-o',T+'a.bc')
r(B+'llvm-link',T+'a.bc',H+'/main.ll','-o',T+'b.bc'); r(B+'opt','-passes=internalize,default<O3>','-internalize-public-api-list=fx_main','-mcpu=gfx1013',T+'b.bc','-o',T+'c.bc')
r(B+'llc','-O3','-mcpu=gfx1013','-filetype=obj',T+'c.bc','-o',T+'d.o'); r(B+'llvm-objcopy','--dump-section','.text='+T+'t.bin','--dump-section','.AMDGPU.config='+T+'cfg.bin',T+'d.o')
code=open(T+'t.bin','rb').read(); cfg=open(T+'cfg.bin','rb').read(); C={a:b for a,b in struct.iter_unpack('<II',cfg)}
print('code',len(code),{hex(a):hex(b) for a,b in C.items()}); r1,r2=C[0xB848],C[0xB84C]
assert C.get(0xB860,0)==0 and not r2&1,'uses scratch memory'
_d=subprocess.run([B+'llvm-objdump','-d','--mcpu=gfx1013',T+'d.o'],capture_output=True,text=True).stdout
assert re.search(r's_load_dwordx2 s\[\d+:\d+\], s\[2:3\], 0x40',_d) and re.search(r'v_lshl_add_u32 v\d+, s4, 3, v0',_d) and re.search(r'v_lshl_add_u32 v\d+, s5, 3, v1',_d),'register layout changed'
r2=(r2&~0x3e)|(4<<1)|0x80|0x100|(1<<11); r2&=~((1<<9)|(1<<10)); r1=(r1&~(1<<23))|(1<<21)|0xC0000000
code+=struct.pack('<I',0xBF9F0000)*64
open(H+'/../gfx_shader.h','w').write('/* made by gpu/build.py from gpu/shade.cl */\n#define FX_RSRC1 0x%xu\n#define FX_RSRC2 0x%xu\nstatic const unsigned fx_shader[]={%s};\n'%(r1,r2,','.join('0x%x'%x for (x,) in struct.iter_unpack('<I',code))))
print(hex(r1),hex(r2),'vgprs',((r1&63)+1)*4); d=subprocess.run([B+'llvm-objdump','-d','--mcpu=gfx1013',T+'d.o'],capture_output=True,text=True).stdout; open(T+'d.s','w').write(d); print(len(d.splitlines()),'lines; relocs:',subprocess.run([B+'llvm-objdump','-r',T+'d.o'],capture_output=True,text=True).stdout.count('R_AMDGPU'),'; image ops:',re.findall(r'image_\w+ .*?dim:\w+',d),'calls',d.count('s_swappc'))
