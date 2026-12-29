import sys
out=open(sys.argv[1],'w')
for a in sys.argv[2:]:
    n,p=a.split('=');s=open(p,'rb').read();out.write('const char eng_%s[]={%s,0};const unsigned eng_%s_len=%d;\n'%(n,','.join(map(str,s)),n,len(s)))
