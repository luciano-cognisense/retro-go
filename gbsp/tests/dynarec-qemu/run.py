import subprocess,struct,sys,os,tempfile,time
ACC=['-accel','tcg,thread=single']
W='/root/w/';B=W+'bench/build/'
def img():
    out=W+'bench/flash.bin'
    subprocess.run([sys.executable,'-m','esptool','--chip','esp32s3','merge_bin','--fill-flash-size','16MB','-o',out,'0x0',B+'bootloader/bootloader.bin','0x8000',B+'partition_table/partition-table.bin','0x10000',B+'bench.bin'],check=True,stdout=subprocess.DEVNULL)
def run(rom,mode,frames=60,dump=0,sl=0,to=240,patch=(),magic=1):
    d=bytearray(open(W+'bench/flash.bin','rb').read()); q=struct.pack('<7I',magic,rom,mode,frames,dump,sl,len(patch))+b''.join(struct.pack('<2I',*x) for x in patch); d[0xe000:0xe000+len(q)]=q
    f=tempfile.NamedTemporaryFile(delete=False,dir='/tmp'); f.write(d); f.close()
    p=subprocess.Popen([W+'qemu/bin/qemu-system-xtensa','-nographic',*ACC,'-machine','esp32s3','-m','8M','-drive',f'file={f.name},if=mtd,format=raw','-global','driver=ssi_psram,property=is_octal,value=true','-global','driver=timer.esp32s3.timg,property=wdt_disable,value=true'],stdout=subprocess.PIPE,stderr=subprocess.STDOUT,stdin=subprocess.DEVNULL)
    import threading; t=threading.Timer(to,p.kill); t.start(); L=[]
    for l in p.stdout:
        l=l.decode('latin1').rstrip(); L.append(l)
        if l=='END' or 'Rebooting' in l: break
    p.kill(); t.cancel(); os.unlink(f.name); return L
if __name__=='__main__':
    img() if sys.argv[1]=='img' else print('\n'.join(x[:400] for x in run(*map(int,sys.argv[1:]))))
