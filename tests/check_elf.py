import struct,sys
from pathlib import Path
b=Path(sys.argv[1]).read_bytes()
assert b[:7]==b'\x7fELF\x01\x01\x01'
_,machine,_,entry,phoff,_,_,_,phsize,phnum,*_=struct.unpack_from('<HHIIIIIHHHHHH',b,16)
assert machine==3 and phsize==32
loads=[];stack=False
for i in range(phnum):
    typ,off,vaddr,paddr,filesz,memsz,flags,align=struct.unpack_from('<8I',b,phoff+i*phsize)
    if typ==1:
        assert not (flags&1 and flags&2) and off+filesz<=len(b) and filesz<=memsz
        loads.append((vaddr,vaddr+memsz,flags))
    if typ==0x6474e551:stack=not flags&1
assert stack and any(lo<=entry<hi and flags&1 for lo,hi,flags in loads)
for off in range(0,min(8192,len(b)-11),4):
    magic,flags,checksum=struct.unpack_from('<3I',b,off)
    if magic==0x1badb002 and (magic+flags+checksum)&0xffffffff==0:break
else:raise AssertionError('Multiboot header missing')
print('PASS ELF32 i386 entry, Multiboot header, separate RX/RW segments, NX stack')
