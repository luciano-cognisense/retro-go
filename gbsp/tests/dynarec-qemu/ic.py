import run,re
run.ACC[:]=['-accel','tcg,thread=single','-icount','shift=2,sleep=off']
from concurrent.futures import ThreadPoolExecutor
N=[l.split()[1] for l in open('names.txt')]; N[4]='carga-C'
def j(a):
    r,m,s=a; L=run.run(r,m,120,0,0,200,(),1|(2 if s else 0)); t=' '.join(L)
    g=re.search(r'GUEST t (\d+) h \w+ H30 (\w+) \| CCOUNT/quadro (\d+)',t); return a,(int(g[1]),g[2],int(g[3])) if g else L[-2:]
jobs=[(r,m,s) for r in (4,12,13) for s in (1,0) for m in (0,1)]
R=dict(ThreadPoolExecutor(2).map(j,jobs))
for r in (4,12,13):
  for s in (1,0):
    a,b=R[r,0,s],R[r,1,s]; print(N[r],'sem desenho' if s else 'com desenho no nucleo 1',a,b,f'razao {a[2]/b[2]:.2f}x' if len(a)==3==len(b) else '')
