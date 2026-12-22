#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Independent synthetic UFW fixtures. No real flash or executable firmware."""
import binascii
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

def crc(data):
    return binascii.crc_hqx(data, 0)

def enc(data):
    key = 0xffff
    out = bytearray()
    for b in data:
        out.append(b ^ (key & 255))
        key = ((key << 1) ^ (0x1021 if key & 0x8000 else 0)) & 0xffff
    return out

def flash(header_ok=True):
    h=bytearray(range(32))
    struct.pack_into('<H', h, 0, crc(h[2:]) ^ (0 if header_ok else 1))
    return bytes(enc(h)) + bytes((i*13+7)%256 for i in range(5670))

def package(identity='FM-1_917', prefix=20, mode='ok'):
    fl=flash(mode!='inner_crc')
    members=[('flash.bin',0,1024,fl,crc(fl)),('ota.bin',100,7040,b'O'*800,crc(b'O'*800)^1)]
    if mode=='no_flash': members=members[1:]
    if mode=='overlap': members[1]=('ota.bin',100,1100,b'O'*800,0)
    if mode=='duplicate': members[1]=('flash.bin',100,7040,b'O'*800,0)
    if mode=='range': members[1]=('ota.bin',100,0xfffffff0,b'O'*800,0)
    if mode=='zero': members[1]=('ota.bin',100,7040,b'',0)
    # Synthetic fixture always has a trailing pad to exercise read-to-end.
    im=bytearray(b'\xff'*8192)
    records=bytearray()
    for name,kind,at,data,checksum in members:
        entry=bytearray(80)
        struct.pack_into('<HHHxxII', entry,0,kind,0,checksum,at,len(data))
        entry[64:64+len(name)]=name.encode()
        records+=enc(entry)
        if at+len(data)<=len(im):im[at:at+len(data)]=data
    head=bytearray(64)
    struct.pack_into('<HIH',head,2,crc(records),len(im),len(members))
    if mode=='count':struct.pack_into('<H',head,8,33)
    if mode=='total':struct.pack_into('<I',head,4,len(im)+1)
    head[16:22]=b'AC791N' if mode!='chip' else b'OTHER!'
    struct.pack_into('<H',head,0,crc(head[2:]))
    im[:64]=enc(head)
    im[64:64+len(records)]=records
    if mode=='header_crc':im[2]^=1
    if mode=='list_crc':im[64+6]^=1
    if mode=='flash_crc':im[1024+100]^=1
    marks=[(ord(ch)+i+1)&255 for i,ch in enumerate(identity)]
    assert 0x7d not in marks
    marks+=[0x7d]*(prefix-len(marks))
    raw=bytearray()
    for i,m in enumerate(marks):
        raw+=im[i*47:(i+1)*47]+bytes([m])
    raw+=im[prefix*47:]
    assert raw[prefix*48+47]!=0x7d
    if mode=='prefix':raw[18*48+47]=ord('Z')+19
    return raw

def main():
    exe=sys.argv[1]
    cases=[
        ('normal',package(),True,'FLASH.BIN CRC OK; 1 non-flash'),
        ('long_prefix',package(prefix=36),True,'36 marker blocks'),
        ('wrong_board',package(identity='SMK-37 Pro_016',prefix=36),False,'NOT AN FM-1 PACKAGE'),
        ('truncated',package()[:-1],False,'BAD UFW HEADER'),
        ('header_crc',package(mode='header_crc'),False,'BAD UFW HEADER'),
        ('list_crc',package(mode='list_crc'),False,'BAD UFW DIRECTORY'),
        ('inner_crc',package(mode='inner_crc'),False,'BAD INNER FLASH HEADER'),
        ('flash_crc',package(mode='flash_crc'),False,'FLASH.BIN CRC FAILED'),
        ('overlap',package(mode='overlap'),False,'BAD MEMBER RANGE OR NAME'),
        ('duplicate',package(mode='duplicate'),False,'BAD MEMBER RANGE OR NAME'),
        ('range',package(mode='range'),False,'BAD MEMBER RANGE OR NAME'),
        ('zero',package(mode='zero'),False,'BAD MEMBER RANGE OR NAME'),
        ('no_flash',package(mode='no_flash'),False,'NO FLASH.BIN'),
        ('count',package(mode='count'),False,'BAD UFW DIRECTORY'),
        ('total',package(mode='total'),False,'BAD UFW HEADER'),
        ('chip',package(mode='chip'),False,'BAD UFW HEADER'),
        ('prefix',package(mode='prefix'),False,'BAD IDENTITY PREFIX'),
        ('short',bytes(20),False,'PACKAGE SIZE UNSUPPORTED'),
    ]
    with tempfile.TemporaryDirectory() as tmp:
        for label,raw,ok,expected in cases:
            path=Path(tmp)/(label+'.fwsc')
            path.write_bytes(raw)
            p=subprocess.run([exe,str(path)],capture_output=True,text=True)
            assert (p.returncode==0)==ok and expected in p.stdout+p.stderr,(label,p.returncode,p.stdout,p.stderr)
            print(label,'OK')
    print('All',len(cases),'read-only FWSC inspection tests passed')
if __name__=='__main__':main()
