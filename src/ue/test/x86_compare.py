import ctypes,random,struct,sys,pefile,capstone,collections,numpy as np
from unicorn import *; from unicorn.x86_const import *
L=ctypes.CDLL('/tmp/fz.so'); Z=1<<21; mem=(ctypes.c_uint8*Z)(); L.init(mem,Z); rnd=random.Random(int(sys.argv[1]))
md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
ins={}
for f in sys.argv[2:]:
    p=pefile.PE(f)
    for s in p.sections:
        if s.Characteristics&0x20000000:
            d=s.get_data(); o=0
            while o<len(d):
                k=0
                for i in md.disasm(d[o:o+4096],0):
                    k=i.address+i.size; m=i.mnemonic
                    if m[0]=='v' or m in('int3','int','in','out','hlt','cpuid','rdtsc','sysenter','retf','call','jmp','ret','les','lds','bound','daa','das','aaa','aas','arpl','into','insb','insd','outsb','outsd','fldenv','fnstenv','xgetbv','lzcnt','tzcnt','popcnt','pcmpestri','pcmpistri','palignr','pshufb','pmovmskb1','fxam','int1','frstor','fnsave','ud2','iretd','aam','aad','cli','sti','salc','enter','wait','lcall','ljmp','loop','loope','loopne','fbld','fbstp','f2xm1','fyl2x','fsin','fcos','fptan','fpatan','fyl2xp1','fsincos','fprem','fprem1','rcpps','rsqrtps','rcpss','rsqrtss','ptest') or m.startswith(('pushf','popf','rep','lock','pmov','pinsrb','pinsrd','pext','round','aes','cmov1')) or 'mm' in i.op_str and 'xmm' not in i.op_str or any(r in i.op_str for r in('ds:','es:','cs:','ss:','gs:','fs:','cr','dr','ds','es,')) and '[' not in i.op_str or 'gs:' in i.op_str or 'fs:' in i.op_str: continue
                    ins.setdefault((m,i.op_str.count('ptr'),i.op_str.count('xmm'),i.size), {})[bytes(i.bytes)]=i.op_str
                o+=max(k,1)
keys=list(ins); print(len(keys),'kinds')
uc=Uc(UC_ARCH_X86,UC_MODE_32); uc.mem_map(0,Z); R=[UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_EDX,UC_X86_REG_EBX,UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_ESI,UC_X86_REG_EDI]; X=[UC_X86_REG_XMM0+i for i in range(8)]
bad=collections.Counter(); n=0; ex={}
UND={'imul':0xD4,'mul':0xD4,'div':0x8D5,'idiv':0x8D5,'shl':0x810,'shr':0x810,'sar':0x10,'shld':0x810,'shrd':0x810,'and':0x10,'or':0x10,'xor':0x10,'test':0x10,'bt':0x8D4|0,'bts':0x894,'btr':0x894,'btc':0x894,'bsf':0x895,'bsr':0x895,'rol':0x800,'ror':0x800,'rcl':0x800,'rcr':0x800}
def fl(): 
    k=rnd.random()
    return rnd.choice([0.0,1.0,-1.0,rnd.uniform(-1e3,1e3),rnd.uniform(-1e10,1e10),rnd.uniform(-1,1),123456.75])
for it in range(int(120000)):
    k=rnd.choice(keys); b=rnd.choice(list(ins[k])); 
    code=0x10000; base=0x100000; data=bytearray(rnd.randbytes(4096))
    if it&1:
        for i in range(0,4096,8): struct.pack_into('<d' if it&2 else '<ff',data,i,*([fl()] if it&2 else [fl(),fl()]))
    regs=[rnd.choice([rnd.getrandbits(32),rnd.getrandbits(8),0,0xFFFFFFFF,0x80000000,rnd.getrandbits(16)]) for _ in range(8)]
    op=ins[k][b]
    if '[' in op or k[0] in('push','pop','leave','pushal','popal','xlatb') or k[0][:4] in('movs','stos','lods','scas','cmps'):
        regs=[base+0x700+rnd.randrange(0,64)*16 for _ in range(8)]
        if '*' in op or '+ e' in op: regs=[rnd.choice([0,1,2,16,32]) if r not in(4,5) else regs[r] for r in range(8)]; regs[rnd.choice([0,1,3])]+=0; 
    regs[4]=base+0x800+rnd.randrange(16)*16
    F=rnd.choice([0,1,0x40,0x80,0x800,0x41,0x8D5]) ; xm=bytearray(data[:128]) if it&1 else bytearray(rnd.randbytes(128)); st=[fl() for _ in range(8)]
    # memory far away: only keep if it lands in the page
    img=bytes(b)+b'\x90'*8
    ctypes.memmove(ctypes.addressof(mem)+code,img,len(img)); ctypes.memmove(ctypes.addressof(mem)+base,bytes(data),4096)
    r=(ctypes.c_uint32*8)(*regs); f=ctypes.c_uint32(F); x=(ctypes.c_uint8*128)(*xm); s=(ctypes.c_double*8)(*st); w=ctypes.create_string_buffer(200)
    e=L.go(r,ctypes.byref(f),x,s,code,1,w); mm=bytes(mem[base:base+4096])
    if e==-1:
        t=w.value.decode()
        if 'reached' in t or 'divided' in t or 'itself' in t: continue
        bad[k[0]+' UNKNOWN '+t]+=1; continue
    uc.mem_write(code,img); uc.mem_write(base,bytes(data)); uc.reg_write(UC_X86_REG_FPCW,0x37F); uc.reg_write(UC_X86_REG_MXCSR,0x1F80); uc.reg_write(UC_X86_REG_FPSW,0); uc.reg_write(UC_X86_REG_FPTAG,0); 
    for i,v in enumerate(regs): uc.reg_write(R[i],v)
    for i in range(8): uc.reg_write(X[i],int.from_bytes(xm[i*16:i*16+16],'little'))
    for i in range(8):
        d=np.longdouble(st[i]).tobytes()[:10]; uc.reg_write(UC_X86_REG_FP0+i,(int.from_bytes(d[:8],'little'),int.from_bytes(d[8:],'little')))
    uc.reg_write(UC_X86_REG_EFLAGS,F|2)
    try: uc.emu_start(code,code+len(b)+0,count=1)
    except UcError as z: continue
    n+=1; E=[]
    if uc.reg_read(UC_X86_REG_EIP)!=e: E.append('eip')
    for i in range(8):
        if uc.reg_read(R[i])!=r[i]: E.append('r%d %x %x'%(i,uc.reg_read(R[i]),r[i]))
    ux=b''.join(uc.reg_read(X[i]).to_bytes(16,'little') for i in range(8))
    if ux!=bytes(x):
        A=np.frombuffer(ux,'<f4');B=np.frombuffer(bytes(x),'<f4'); A2=np.frombuffer(ux,'<f8');B2=np.frombuffer(bytes(x),'<f8')
        if not (np.array_equal(A,B,equal_nan=True) or np.array_equal(A2,B2,equal_nan=True)): E.append('xmm '+ux[(j:=[i for i in range(8) if ux[i*16:i*16+16]!=bytes(x)[i*16:i*16+16]][0])*16:j*16+16].hex()+' '+bytes(x)[j*16:j*16+16].hex()+' was '+bytes(xm[j*16:j*16+16]).hex())
    um=bytes(uc.mem_read(base,4096))
    if um!=mm and k[0]!='fxsave': E.append('mem')
    m=0x8D5&~UND.get(k[0],0)
    if (uc.reg_read(UC_X86_REG_EFLAGS)^f.value)&m: E.append('fl %x %x'%(uc.reg_read(UC_X86_REG_EFLAGS)&0x8D5,f.value&0x8D5))
    if k[0][0]=='f' and k[0] not in('fxsave','fincstp','fdecstp'):
        T=[]
        for i in range(8):
            a,c=uc.reg_read(UC_X86_REG_FP0+i); T.append(float(np.frombuffer(a.to_bytes(8,'little')+c.to_bytes(2,'little')+b'\0'*6,np.longdouble)[0]))
        if not np.allclose(T,list(s),rtol=1e-12,equal_nan=True): E.append('st')
    if E: bad[k[0]]+=1; ex.setdefault(k[0],(b.hex(),op,E,regs if 0 else ''))
print(n,'run',sum(bad.values()),'different')
for a,c in bad.most_common(40): print(c,a,ex.get(a))
