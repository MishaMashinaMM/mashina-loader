#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Synthetic plan fixtures for exact SUM-1 destination and MASHINA source."""
import subprocess
import tempfile
import sys
from pathlib import Path
import test_fwsc_app as app

def main():
    app.FLASH=0x93000
    original=app.make_flash
    def tagged(tag):
        raw=original('ok')
        raw[0x40e0:0x4100]=app.enc(tag,app.KEY^(0xe0>>2))
        return raw
    mashina=tagged(b'MASHINA-FM1-LIB96-MPS2-ABI-0001'.ljust(32,b'\0'))
    hybrid=original('ok')
    def target(mode):
        raw=original(mode)
        raw[0x40e0:0x4100]=app.enc(b'\xff'*32,app.KEY^(0xe0>>2))
        return raw
    app.make_flash=target
    def package(mode='ok'):
        raw=app.package(mode)
        for i,c in enumerate('FM-1_8915'):raw[48*i+47]=(ord(c)+i+1)&255
        return raw
    fw=package()
    current=mashina+bytearray(b'\xff'*(0x100000-len(mashina)))
    for addr in (0x9f000,0xa0000,0xbffff,0xd6000,0xd7000,0xd8000,0xd9000,0xe4000,0xe9000,0xff000):current[addr]=0
    with tempfile.TemporaryDirectory() as directory:
        p=Path(directory)/'target.fws';q=Path(directory)/'device.bin'
        def run(name,pkg,flash,mode,expected,ok=False):
            p.write_bytes(pkg);q.write_bytes(flash)
            r=subprocess.run([sys.argv[1],str(p),str(q),mode],capture_output=True,text=True)
            assert (r.returncode==0)==ok and expected in r.stdout,(name,r.returncode,r.stdout,r.stderr)
            print(name,'OK')
        run('no settings yet; all foreign data ignored',fw,current,'ok','DRY RUN OK: 1 142 0',True)
        for addr in (0xfc000,0xfd123,0xfefff):current[addr]=0
        run('exact three SUM1 settings sectors',fw,current,'ok','DRY RUN OK: 1 142 3',True)
        run('wrong identity',app.package('ok'),current,'ok','MASHINA TO SUM1 MISMATCH')
        other=hybrid+current[len(hybrid):]
        run('HYBRID source refused',fw,other,'ok','MASHINA TO SUM1 MISMATCH')
        other=target('ok')+current[len(mashina):]
        run('SUM1 source refused',fw,other,'ok','MASHINA TO SUM1 MISMATCH')
        def wrong_tag(mode):
            raw=target(mode);raw[0x40ff]^=1;return raw
        app.make_flash=wrong_tag
        run('non-FF raw target padding rejected despite empty printed tag',package(),current,'ok','MASHINA TO SUM1 MISMATCH')
        app.make_flash=target
        run('settings read error',fw,current,'reset_io','DEVICE FLASH READ FAILED')
        run('changed package after validation',fw,current,'mutate','FLASH.BIN CRC FAILED')
        run('changed planned sector',fw,current,'mutate_sector','FLASH.BIN CRC FAILED')
        app.FLASH=0xa000
        run('wrong app end',package(),current,'ok','MASHINA TO SUM1 MISMATCH')
    print('All 10 SUM1 plan tests passed')
if __name__=='__main__':main()
