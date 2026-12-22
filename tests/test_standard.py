#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Independent UFW package fixtures, variable PRCT bounds, arbitrary tags,
addressed resources, same/new/corrupt applications and full-byte write checks."""
import subprocess, tempfile, sys, struct
from pathlib import Path
import test_fwsc_app as app

def pack(raw,identity='FM-1_7777',resources=(),extra=(),marker_count=20):
    members=[(0,'flash.bin',0,raw),(100,'ota.bin',0,b'TEST OTA - NEVER EXECUTED')]
    members.extend(resources);members.extend(extra)
    offset=0x1000
    records=bytearray()
    image=bytearray(b'\xff'*offset)
    for typ,name,dest,data in members:
        entry=bytearray(80)
        struct.pack_into('<HHHxxII',entry,0,typ,0,app.crc(data),offset,len(data))
        struct.pack_into('<I',entry,0x14,dest)
        entry[64:64+len(name)]=name.encode()
        records+=app.enc(entry)
        image+=data;offset+=len(data)
    hdr=bytearray(64)
    struct.pack_into('<HIH',hdr,2,app.crc(records),len(image),len(members))
    hdr[16:22]=b'AC791N'
    struct.pack_into('<H',hdr,0,app.crc(hdr[2:]))
    image[:64]=app.enc(hdr);image[64:64+len(records)]=records
    marks=[(ord(c)+i+1)&255 for i,c in enumerate(identity)]+[0x7d]*(marker_count-len(identity))
    out=bytearray()
    for i,m in enumerate(marks):out+=image[47*i:47*(i+1)]+bytes([m])
    return out+image[47*marker_count:]

def raw_flash(end,tag,seq=False):
    app.FLASH=end;raw=app.make_flash('ok')
    # Independent fixtures: even erased/plain or unknown identities are accepted.
    raw[0x40e0:0x4100]=app.enc(tag.ljust(32,b'\0'),app.KEY^(0xe0>>2))
    if seq:
        # Replace the old USR descriptor with a valid SEQ64 record.
        off=0xc0
        raw[app.BASE+off:app.BASE+off+32]=app.enc(app.rec('SEQ64',end+0x2000,0x1000,0x92,index=1),app.KEY^(off>>2))
    return raw

def main():
    initial=raw_flash(0x93000,b'MASHINA-FM1-LIB96-MPS2-ABI-0001')
    dev=bytearray((i^(i>>8))&255 for i in range(0x100000))
    dev[:len(initial)]=initial
    with tempfile.TemporaryDirectory() as directory:
        p=Path(directory)/'target.fwsc';q=Path(directory)/'device.bin';out=Path(directory)/'after.bin'
        def run(name,pkg,flash,expected=None,error=None,mode='ok'):
            p.write_bytes(pkg);q.write_bytes(flash)
            if out.exists():out.unlink()
            r=subprocess.run([sys.argv[1],str(p),str(q),str(out),mode],capture_output=True,text=True)
            if error:
                assert r.returncode!=0 and error in r.stdout and not out.exists(),(name,r.returncode,r.stdout,r.stderr)
            else:
                assert r.returncode==0 and 'INSTALL OK verified 256 reset 0' in r.stdout,(name,r.returncode,r.stdout,r.stderr)
                assert out.read_bytes()==expected,(name,'full flash mismatch')
            print(name,'OK')
        def expected(raw,flash,resources=()):
            result=flash.copy()
            result[0x4000:len(raw)]=raw[0x4000:]
            for typ,name,addr,data in resources:result[addr:addr+len(data)]=data
            return result
        raw=raw_flash(0x93000,b'UNRELATED-FIRMWARE')
        run('arbitrary FM-1 ID and unknown tag, retain all outside package',pack(raw),dev,expected(raw,dev))
        run('identical package performs zero change',pack(initial),dev,dev)
        blank=dev.copy();blank[0x4000:0x4100]=b'\xff'*256
        run('recover corrupt app with valid boot key',pack(raw),blank,expected(raw,blank))
        for end in (0xa000,0xba000,0xfc000):
            variable=raw_flash(end,b'OTHER',seq=True)
            run('metadata range and SEQ64 %x'%end,pack(variable,marker_count=32),dev,expected(variable,dev))
        run('MiniFM alias',pack(raw,'MiniFM_016'),dev,expected(raw,dev))
        run('wrong model',pack(raw,'SMK-37_123'),dev,error='NOT AN FM-1 PACKAGE')
        # Two resources in VM and USR; check both even if out of order.
        resources=[(101,'wave.bin',0x95000,b'\x12'*4096),(101,'bank.bin',0x93000,b'\x34'*4096)]
        run('two explicitly addressed data resources',pack(raw,resources=resources),dev,expected(raw,dev,resources))
        for name,addr,data in [('missing address',0,b'\x12'*4096),
                              ('boot',0x1000,b'\x12'*4096),
                              ('app overlap',0x92000,b'\x12'*4096),
                              ('protected reserve',0xff000,b'\x12'*4096),
                              ('BTIF',0x94000,b'\x12'*4096),
                              ('outside declared region',0xc0000,b'\x12'*4096),
                              ('unaligned',0x93001,b'\x12'*4096),
                              ('not whole sectors',0x93000,b'\x12'*100),
                              ('cross region boundary',0x93000,b'\x12'*8192)]:
            run(name+' refused',pack(raw,resources=[(101,'res.bin',addr,data)]),dev,error='RESOURCE ADDRESS UNSUPPORTED')
        overlap=[(101,'r1',0x95000,b'\x12'*4096),(101,'r2',0x95000,b'\x34'*4096)]
        run('overlapping resources refused',pack(raw,resources=overlap),dev,error='RESOURCE ADDRESS UNSUPPORTED')
        damaged=pack(raw,resources=resources);damaged[-1]^=1
        run('resource checksum refused',damaged,dev,error='RESOURCE CRC FAILED')
        run('unknown package member refused',pack(raw,extra=[(102,'data.bin',0x95000,b'\x12'*4096)]),dev,error='UNSUPPORTED PACKAGE MEMBER')
        run('changed same-unit backup refused',pack(raw),dev,error='BACKUP DOES NOT MATCH DEVICE',mode='wrong-backup')
        run('changed source refused before erase',pack(raw),dev,error='FWSC SECTOR READ OR CRC ERROR',mode='changed-source')
    print('All standard planner/installer tests passed')
if __name__=='__main__':main()
