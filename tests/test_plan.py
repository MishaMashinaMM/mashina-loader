#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Independent synthetic package/device, no captured firmware or hardware data."""
import binascii
import subprocess
import sys
import tempfile
from pathlib import Path
import test_fwsc_app as app

def main():
    app.FLASH=0x93000
    raw=app.make_flash('ok')
    package=app.package('ok')
    device=raw+bytearray(b'\xff'*(0x100000-len(raw)))
    want_crc='CRC32 %08x %08x'%(binascii.crc32(raw[0x4000:0x5000]),binascii.crc32(raw[0x92000:0x93000]))
    with tempfile.TemporaryDirectory() as d:
        p=Path(d)/'test.fwsc'; q=Path(d)/'device.bin'
        def run(name,fw,flash,mode,expected,ok=False):
            p.write_bytes(fw);q.write_bytes(flash)
            r=subprocess.run([sys.argv[1],str(p),str(q),mode],capture_output=True,text=True)
            assert (r.returncode==0)==ok and expected in r.stdout,(name,r.returncode,r.stdout,r.stderr)
            if ok:assert want_crc in r.stdout,(name,r.stdout)
            print(name,'OK')
        run('identical app',package,device,'ok','DRY RUN OK: 0 143 0',True)
        modified=device.copy()
        for pos in (0x4200,0x5001,0x92fff,0xd6000,0xfdfff,0x0001+0x98000,0xff123):
            modified[pos]^=1
        run('changed sectors and reset data; unrelated bytes ignored',package,modified,'ok','DRY RUN OK: 3 140 2',True)
        wrong=device.copy();wrong[0x40ff]^=1
        run('exact target tag required',package,wrong,'ok','HYBRID PROFILE MISMATCH')
        run('corrupted package after validation',package,device,'mutate','FLASH.BIN CRC FAILED')
        run('changed source sector after plan',package,device,'mutate_sector','FLASH.BIN CRC FAILED')
        run('app read failure',package,device,'io','DEVICE FLASH READ FAILED')
        run('reset read failure',package,device,'reset_io','DEVICE FLASH READ FAILED')
        run('unprepared plan',package,device,'unprepared','PLAN NOT PREPARED')
        app.FLASH=0xa000
        run('unsupported package range',app.package('ok'),device,'ok','HYBRID PROFILE MISMATCH')
        app.FLASH=0x93000
        original=app.make_flash
        def bad_tag(mode):
            data=original(mode);data[0x40ff]^=1
            return data
        app.make_flash=bad_tag
        run('exact package tag required',app.package('ok'),device,'ok','HYBRID PROFILE MISMATCH')
    print('All 10 installation dry-run tests passed')
if __name__=='__main__':main()
