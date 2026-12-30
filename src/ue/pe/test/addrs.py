import subprocess,re,struct
t=subprocess.run(['llvm-pdbutil','dump','-symbols','-globals','-section-headers','game.pdb'],capture_output=True,text=True).stdout
secs=[int(x,16) for x in re.findall(r'^\s*([0-9A-F]+) virtual address',t,re.M)]
pc={}
for m in re.finditer(r'S_(?:GPROC32|LPROC32|GDATA32|LDATA32|PUB32)[^`]*`([^`]+)`[^\n]*\n[^\n]*?addr = (\d+):(\d+)',t): pc.setdefault(m[1],secs[int(m[2])-1]+int(m[3]))
for m in re.finditer(r'S_(?:GPROC32|LPROC32)[^`]*`([^`]+)`\n(?:[^\n]*\n){0,1}?[^\n]*addr = (\d+):(\d+)',t): pc.setdefault(m[1],secs[int(m[2])-1]+int(m[3]))
co={l.split()[-1]:int(l.split()[0],16) for l in subprocess.run(['nm','game.so'],capture_output=True,text=True).stdout.splitlines() if len(l.split())==3}
if __name__=='__main__':
    names={'ADD':'add_money','HURT':'ped_hurt','MANY':'many','PLAYER':'get_player','MONEY':'g_money','SPEED':'g_speed','SETSP':'set_speed','REG':'register_script'}
    d=open('game.exe','rb').read(); pe=struct.unpack_from('<I',d,60)[0]; ns=struct.unpack_from('<H',d,pe+6)[0]; so=pe+24+struct.unpack_from('<H',d,pe+20)[0]
    def foff(r):
        for i in range(ns):
            vs,va,rs,ra=struct.unpack_from('<IIII',d,so+40*i+8)
            if va<=r<va+rs: return ra+r-va
    o=''.join('#define A_%s 0x%x\n'%(k,pc[v]) for k,v in names.items()); b=d[foff(pc['add_money']):][:36]; o+='#define P_ADD "%s"\n'%' '.join('%02X'%x for x in b); open('addr.h','w').write(o); print(o)
    m=open('game.map','rb').read(); h=struct.unpack_from('<4s8I2Q40s',m,0); print(h); at=struct.calcsize('<4s8I2Q40s')+h[5]*20+h[8]*12; F={}; ok=bad=0; inv={v:k for k,v in pc.items()}; ci={v:k for k,v in co.items()}
    for i in range(h[6]):
        a,c,s,hw,sg=struct.unpack_from('<IIBBH',m,at+i*12); F[a]=(c,sg); n=inv.get(a); 
        if n in co: 
            if co[n]==c: ok+=1
            else: bad+=1; print('wrong',n,ci.get(c))
    at+=h[6]*12; print('right',ok,'wrong',bad); 
    for i in range(h[7]): a,c=struct.unpack_from('<II',m,at+i*8); print('var',inv.get(a,hex(a)),ci.get(c,hex(c)))
    sig=lambda x:''.join('.if?'[x>>(2*i)&3] for i in range(8))
    for v in list(names.values())+['ped_mix','ped_hp','ped_name','sys_5','sys_9','game_log']: print(v,F.get(pc.get(v,-1)) and (hex(F[pc[v]][0]),sig(F[pc[v]][1])))
