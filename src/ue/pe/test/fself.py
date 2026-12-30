import struct,sys
d=open(sys.argv[1],'rb').read(); X=struct.pack; ph=struct.unpack_from('<Q',d,32)[0]; n=struct.unpack_from('<H',d,56)[0]; P=[struct.unpack_from('<IIQQQQQQ',d,ph+56*i) for i in range(n)]; L=[(i,p) for i,p in enumerate(P) if p[0]==1]
# headers in front, then each piece
hs=0x20+(len(L)+1)*32; o=0x8000; ents=b''; out=b''
for i,p in L: ents+=X('<QQQQ',0x800|i<<20,o,p[5],p[5]); out+=d[p[2]:p[2]+p[5]]; o+=p[5]
ents+=bytes(32); e=bytearray(d[:64]); struct.pack_into('<Q',e,32,64)
s=(b'\x4f\x15\x3d\x1d'+bytes(20)+X('<H',len(L)+1)+bytes(6)+ents+bytes(e)+d[ph:ph+56*n]).ljust(0x8000,b'\0')+out; open(sys.argv[2],'wb').write(s)
