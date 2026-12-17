import re,sys
from concurrent.futures import ThreadPoolExecutor
from run import run
N=[l.split()[1] for l in open('names.txt')]
fr=int(sys.argv[1]); sl=int(sys.argv[2]) if len(sys.argv)>2 else 0
def job(a): return a,run(a[0],a[1],fr,1,sl,200)
R=dict(ThreadPoolExecutor(2).map(job,[(r,m) for r in range(16) for m in (0,1)]))
from PIL import Image
for r in range(16):
    o=[]
    for m in (0,1):
        L=R[r,m]; F=[l for l in L if re.match(r'F\d',l)]; ok='END' in L
        D=[l for l in L if l.startswith('DUMP')]
        if D:
            b=D[0][5:]; px=[int(b[i:i+4],16) for i in range(0,len(b),4)]
            im=Image.new('RGB',(240,160)); im.putdata([((p>>11)*255//31,((p>>5)&63)*255//63,(p&31)*255//31) for p in px]); im.save(f'shot_{r}_{m}.png')
        o.append((ok,F,[l for l in L if 'SAVE/' in l or 'GBAJIT' in l or 'emitter' in l or 'Guru' in l]))
    k=lambda f:dict(re.findall(r'(\w+) ([0-9a-f]+)',f.split(' ',1)[1]))
    a,b=[k(x[1][-1]) if x[1] else {} for x in o]
    first=next((x.split()[0] for x,y in zip(o[0][1],o[1][1]) if {q:v for q,v in k(x).items() if q!='pc'}!={q:v for q,v in k(y).items() if q!='pc'}),None)
    print(f"{r:2} {N[r]:12} end {o[0][0]}/{o[1][0]} r12 int={a.get('r12')} jit={b.get('r12')} iguais:",' '.join(q for q in a if a[q]==b.get(q)),'| difere:',' '.join(q for q in a if a[q]!=b.get(q)),'| 1a dif',first,o[0][2],o[1][2])
