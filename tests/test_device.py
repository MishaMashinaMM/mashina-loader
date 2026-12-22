#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Read-only target compatibility tests with synthetic flash dumps."""
from test_fwsc_app import make_flash, crc
import struct
import subprocess
import tempfile
from pathlib import Path
import sys

def dump(mode='ok',fallback=False):
    raw=make_flash(mode)
    raw+=b'\xff'*(0x100000-len(raw))
    if fallback:
        page=bytearray(8)
        page[0]=1
        page[5:7]=struct.pack('<H',0x980f)
        raw[-256:-246]=page+struct.pack('<H',crc(page))
    return raw

def main():
    exe=sys.argv[1]
    cases=[
        ('match',dump(),0x100000,0x980f,0x980f,True,'fallback 0'),
        ('fallback',dump(fallback=True),0x100000,0xffff,0x980f,True,'fallback 1'),
        ('wrong_geometry',dump(),0x200000,0x980f,0x980f,False,'DEVICE GEOMETRY MISMATCH'),
        ('wrong_efuse',dump(),0x100000,0x970f,0x980f,False,'DEVICE KEY MISMATCH OR INVALID'),
        ('missing_fallback',dump(),0x100000,0xffff,0x980f,False,'DEVICE KEY MISMATCH OR INVALID'),
        ('wrong_package_key',dump(),0x100000,0x980f,0x1234,False,'DEVICE KEY MISMATCH OR INVALID'),
        ('bad_config_crc',dump('key_crc'),0x100000,0x980f,0x980f,False,'DEVICE KEY MISMATCH OR INVALID'),
        ('bad_blob_crc',dump('blob_crc'),0x100000,0x980f,0x980f,False,'DEVICE KEY MISMATCH OR INVALID'),
        ('bad_top',dump('top_crc'),0x100000,0x980f,0x980f,False,'DEVICE BOOT LAYOUT UNSUPPORTED'),
        ('bank',dump('bank'),0x100000,0x980f,0x980f,False,'DEVICE BOOT LAYOUT UNSUPPORTED'),
        ('wrong_current_app_key',dump('wrong_key'),0x100000,0x980f,0x980f,False,'DEVICE BOOT LAYOUT UNSUPPORTED'),
        ('short_read',bytes(12),0x100000,0x980f,0x980f,False,'DEVICE FLASH READ FAILED'),
    ]
    with tempfile.TemporaryDirectory() as d:
        for label,raw,cap,efuse,pkey,ok,want in cases:
            p=Path(d)/(label+'.bin');p.write_bytes(raw)
            r=subprocess.run([exe,str(p),hex(cap),hex(efuse),hex(pkey)],capture_output=True,text=True)
            assert (r.returncode==0)==ok and want in r.stdout+r.stderr,(label,r.returncode,r.stdout,r.stderr)
            print(label,'OK')
    print('All',len(cases),'target compatibility tests passed')
if __name__=='__main__':main()
