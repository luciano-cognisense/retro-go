import re,struct,sys
from run import run
from concurrent.futures import ThreadPoolExecutor
def stub(rom,n):
    d=open(f'roms/r{rom}.gba','rb').read()
    if rom==1: # thumb: mov r7,n ; b/ldr...
        hits=[i for i in range(0xc0,len(d)-4,2) if struct.unpack_from('<H',d,i)[0]==(0x2000|7<<8|(n&255)) and (d[i+3]&0xF8) in(0xF0,)]
        return hits,0x46C0,2
    U=lambda i:struct.unpack_from('<I',d,i)[0]
    hits=[i for i in range(0xc0,len(d)-12,4) if U(i)==(0xE3A0C000|(n&255)) and U(i+8)>>24==0xEA and U(i+4)&0xFFFFF000 in(0xE38CC000,) and (U(i+4)&0xFF)==n>>8]
    return hits,0xE1A00000,4
def go(a):
    rom,mode=a; pat=[];fails=[]
    for _ in range(40):
        for t in range(3):
            L=run(rom,mode,8,0,0,60,pat); F=[l for l in L if re.match(r'F8 ',l)]
            if F: break
        if not F: fails.append('CRASH '+' '.join(l[:90] for l in L if 'Guru' in l)); break
        n=int(re.search(r'r12 (\w+)',F[0])[1],16) if rom!=1 else int(re.search(r'r7 (\w+)',F[0])[1],16)
        if n==0: fails.append('FIM'); break
        fails.append(n); h,nop,sz=stub(rom,n)
        if len(h)!=1: fails.append(f'stub? {h}'); break
        # replace every instruction of the stub until after its branch
        d=open(f'roms/r{rom}.gba','rb').read(); i=h[0]
        if sz==4:
            while True:
                w=struct.unpack_from('<I',d,i)[0]; pat+= [(i,0x0000),(i+2,0xE1A0)]
                i+=4
                if w>>24==0xEA: break
        else:
            while True:
                w=struct.unpack_from('<H',d,i)[0]; pat.append((i,nop)); i+=2
                if w>>11==0x1C: break
                if w>>11==0x1E: pat.append((i,nop)); i+=2; break
        if len(pat)>190: fails.append('max');break
    return a,fails
if __name__=='__main__':
    for a,f in ThreadPoolExecutor(2).map(go,[(0,0),(0,1)]): print(['arm','thumb','memory'][a[0]],['interp','dynarec'][a[1]],f)
