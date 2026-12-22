#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Synthetic inner JLFS/SFC fixtures using independent Python ENC/CRC."""
import binascii
import struct
import subprocess
import tempfile
from pathlib import Path
import sys
KEY=0x980f
BASE=0x4000
FLASH=0xa000

def crc(b):return binascii.crc_hqx(b,0)

def enc(b,key=0xffff):
    d=bytearray()
    for x in b:
        d.append(x^(key&255))
        key=((key<<1)^(0x1021 if key&0x8000 else 0))&0xffff
    return d

def rec(name,offset,n,attr,dcrc=0xffff,index=0):
    b=struct.pack('<HIIBBH16s',dcrc,offset,n,attr,0xff,index,name.encode().ljust(16,b'\0'))
    return struct.pack('<H',crc(b))+b

def make_flash(mode):
    f=bytearray(b'\xff'*FLASH)
    head=bytearray(32)
    struct.pack_into('<I',head,8,0xff000)
    head[12:14]=b'\x10\x10'
    if mode=='geometry':head[13]=8
    struct.pack_into('<H',head,0,crc(head[2:]))
    f[:32]=enc(head)
    boot=b'\x55'*128
    cfg_blob=bytearray([16]*16+[0]*16)
    for i in range(16):cfg_blob[16+i]=cfg_blob[15-i]^(0 if KEY>>i&1 else 255)
    cfg_blob+=struct.pack('<H',crc(cfg_blob)^(1 if mode=='key_crc' else 0))+b'[TEST]\r\n'
    keyoff=0xa0+len(boot)
    f[0xa0:keyoff]=boot
    f[keyoff:keyoff+len(cfg_blob)]=cfg_blob
    tops=[
        rec('uboot.boot',0xa0,len(boot),0,crc(boot)),
        rec('isd_config.ini',keyoff,len(cfg_blob),2,crc(cfg_blob)^(1 if mode=='blob_crc' else 0)),
        rec('app_dir_head',BASE,0xffffffff if mode!='bank' else 0x180,0x81),
        rec('key_mac',0xff000,0x1000,0x12,index=0xffff)]
    f[32:0xa0]=b''.join(enc(r) for r in tops)
    if mode=='top_crc':f[0x40]^=1
    app=bytes((i*9+37)%256 for i in range(0x4f13))
    cfg=b'TEST CONFIG NONEXECUTABLE'*7
    aoff=0x120;coff=aoff+len(app);end=coff+len(cfg)
    area=bytearray(b'\xff'*end)
    files=[
        rec('app.bin',aoff,len(app),0x82,crc(app)^(1 if mode=='app_crc' else 0)),
        rec('cfg_tool.bin',coff if mode!='file_overlap' else aoff+8,len(cfg),0x82,crc(cfg)^(1 if mode=='cfg_crc' else 0)),
        rec('VM',FLASH if mode!='region_overlap' else FLASH-0x1000,0x1000,0x12),
        rec('PRCT',0,FLASH,0x92),
        rec('BTIF',FLASH+0x1000,0x1000,0x92),
        rec('USR',FLASH+0x2000,0x1000,0x92,index=1 if mode!='no_end' else 0)]
    area[32:32+len(b''.join(files))]=b''.join(files)
    area[0xe0:0x100]=b'MASHINA-HYBRID-CLEAN-0001'.ljust(32,b'\0')
    area[aoff:aoff+len(app)]=app;area[coff:coff+len(cfg)]=cfg
    area[:32]=rec('app_area_head',0x02000120 if mode!='entry' else 0x02000000,end,0x83,crc(area[32:])^(1 if mode=='area_crc' else 0))
    key=KEY^(1 if mode=='wrong_key' else 0)
    for p in range(0,end,32):f[BASE+p:BASE+min(end,p+32)]=enc(area[p:p+32],key^((p>>2)&0xffff))
    return f

def package(mode):
    flash=make_flash(mode)
    ota=b'NONEXECUTABLE TEST DATA'*13
    offset=0x400
    otaoff=offset+len(flash)
    im=bytearray(b'\xff'*(otaoff+len(ota)+31))
    records=bytearray()
    for kind,name,start,b in [(0,'flash.bin',offset,flash),(100,'ota.bin',otaoff,ota)]:
        e=bytearray(80);struct.pack_into('<HHHxxII',e,0,kind,0,crc(b),start,len(b));e[64:64+len(name)]=name.encode()
        records+=enc(e);im[start:start+len(b)]=b
    hdr=bytearray(64);struct.pack_into('<HIH',hdr,2,crc(records),len(im),2);hdr[16:22]=b'AC791N';struct.pack_into('<H',hdr,0,crc(hdr[2:]))
    im[:64]=enc(hdr);im[64:64+len(records)]=records
    name='FM-1_917';marks=[(ord(c)+i+1)&255 for i,c in enumerate(name)]+[0x7d]*(20-len(name))
    raw=bytearray()
    for i,m in enumerate(marks):raw+=im[47*i:47*(i+1)]+bytes([m])
    raw+=im[20*47:]
    assert raw[20*48+47]!=0x7d
    return raw

def main():
    exe=sys.argv[1]
    expected={'ok':'APP CRC OK','area_crc':'area CRC UNVERIFIED','geometry':'LAYOUT NOT SUPPORTED',
              'key_crc':'BAD PACKAGE KEY RECORD','blob_crc':'BAD PACKAGE KEY RECORD','bank':'LAYOUT NOT SUPPORTED',
              'top_crc':'BAD JLFS DIRECTORY','app_crc':'DECRYPTED FILE CRC FAILED','cfg_crc':'DECRYPTED FILE CRC FAILED',
              'file_overlap':'LAYOUT NOT SUPPORTED','region_overlap':'LAYOUT NOT SUPPORTED',
              'wrong_key':'BAD JLFS DIRECTORY','entry':'LAYOUT NOT SUPPORTED','no_end':'BAD JLFS DIRECTORY'}
    with tempfile.TemporaryDirectory() as d:
        for mode,want in expected.items():
            p=Path(d)/(mode+'.fwsc');p.write_bytes(package(mode))
            r=subprocess.run([exe,'--deep',str(p)],capture_output=True,text=True)
            ok=mode in ('ok','area_crc')
            assert (r.returncode==0)==ok and want in r.stdout+r.stderr,(mode,r.returncode,r.stdout,r.stderr)
            if ok:assert 'key 980F' in r.stdout and 'MASHINA-HYBRID-CLEAN-0001' in r.stdout
            print(mode,'OK')
    print('All',len(expected),'deep application inspection tests passed')
if __name__=='__main__':main()
