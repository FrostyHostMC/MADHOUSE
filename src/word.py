# The MADHOUSE lettering: one stroke weight, every top is a roof. Shared by the icon and the interface.
G={ # letter: (width, strokes)
'M':(1.06,[[(0,0),(0,.66),(.27,1),(.53,.5),(.79,1.16),(1.06,.70),(1.06,0)]]),
'A':(.80,[[(0,0),(.40,1.0),(.80,0)],[(.17,.26),(.63,.26)]]),
'D':(.70,[[(0,0),(0,.94),(.40,.94),(.70,.66),(.70,.28),(.40,0),(-.06,0)]]),
'H':(.70,[[(0,-.06),(0,1.0)],[(.70,-.06),(.70,1.0)],[(0,.47),(.70,.47)]]),
'O':(.76,[[(.38,0),(0,0),(0,.62),(.38,1.0),(.76,.62),(.76,0),(.38,0)]]),
'U':(.70,[[(0,1.0),(0,.28),(.28,0),(.42,0),(.70,.28),(.70,1.0)]]),
'S':(.62,[[(.62,.94),(.22,.94),(0,.72),(0,.66),(.62,.32),(.62,.22),(.42,0),(0,0)]]),
'E':(.58,[[(.60,.94),(0,.94),(0,0),(.60,0)],[(0,.47),(.50,.47)]])}
SW=.125;GAP=.30
def layout(t='MADHOUSE'):
    x=SW/2;o=[]
    for c in t:
        w,ss=G[c]
        for s in ss:o.append([(x+a,b) for a,b in s])
        x+=w+GAP
    return x-GAP+SW/2,o
def svg():
    w,o=layout();H=1.34;p=''.join('M'+'L'.join('%d %d'%(round(a*100),round((1.24-b)*100)) for a,b in s) for s in o)
    return '<svg class="wm" viewBox="0 0 %d %d" role="img" aria-label="MADHOUSE"><path d="%s" fill="none" stroke="currentColor" stroke-width="%.1f" stroke-miterlimit="8"/></svg>'%(round(w*100),134,p,SW*100)
MARK='M10 100V40L30 14 54 51 74 2 96 36V100ZM52 52a9 9 0 0 0-5 16.500l-3 17.500h16l-3-17.500A9 9 0 0 0 52 52Z'
if __name__=='__main__': print(svg())
