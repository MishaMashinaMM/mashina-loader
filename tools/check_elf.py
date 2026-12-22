#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check flat RAM-linked ELF32 images before producing any downloadable probe."""
from pathlib import Path
import struct,sys
elf=Path(sys.argv[1]).read_bytes(); raw=Path(sys.argv[2]).read_bytes()
base,limit=int(sys.argv[3],0),int(sys.argv[4],0)
assert elf[:6]==b'\x7fELF\x01\x01', 'expected ELF32 little endian'
hdr=struct.unpack_from('<16sHHIIIIIHHHHHH',elf)
entry,shoff,shentsize,shnum=hdr[4],hdr[6],hdr[11],hdr[12]
assert entry==base and shentsize==40 and 0<len(raw)<=limit-base
ranges=[]
for i in range(shnum):
    name,typ,flags,addr,off,size,link,info,align,entsize=struct.unpack_from('<10I',elf,shoff+i*shentsize)
    if not flags&2 or not size: continue
    assert base<=addr<limit and size<=limit-addr, f'allocated section outside RAM: 0x{addr:x}+{size}'
    if typ!=8: # allocated initialized sections must be captured in the flat binary
        assert addr-base+size<=len(raw), 'initialized data missing from raw binary'
        assert elf[off:off+size]==raw[addr-base:addr-base+size], 'raw data mismatch'
    ranges.append((addr,addr+size))
assert ranges and min(a for a,b in ranges)==base
print(f'{sys.argv[1]}: entry 0x{entry:08x}, image {len(raw)} B, resident RAM span {max(b for a,b in ranges)-base} B; all allocated sections in allowed RAM')
