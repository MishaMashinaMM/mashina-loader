#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Independent synthetic cross-family target; verify both exact tags and reset set."""
import subprocess
import tempfile
import sys
from pathlib import Path
import test_fwsc_app as app

def main():
    clean_pool='--clean-pool' in sys.argv
    app.FLASH=0x93000
    original=app.make_flash
    hybrid=original('ok')
    old_pkg=app.package('ok')
    def target(mode):
        data=original(mode)
        data[0x40e0:0x4100]=app.enc(b'MASHINA-FM1-LIB96-MPS2-ABI-0001'.ljust(32,b'\0'), app.KEY^(0xe0>>2))
        return data
    app.make_flash=target
    mashina=target('ok')
    def v11_package(mode):
        pkg=app.package(mode)
        for i,c in enumerate('FM-1_924'):pkg[48*i+47]=(ord(c)+i+1)&255
        return pkg
    new_pkg=v11_package('ok')
    device=hybrid+bytearray(b'\xff'*(0x100000-len(hybrid)))
    for addr in (0xd6000,0xd7000,0xfc000,0xfd000):device[addr]=0
    with tempfile.TemporaryDirectory() as directory:
        p=Path(directory)/'target.fws';q=Path(directory)/'device.bin'
        def run(name,pkg,flash,mode,expected,ok=False):
            p.write_bytes(pkg);q.write_bytes(flash)
            r=subprocess.run([sys.argv[1],str(p),str(q),mode],capture_output=True,text=True)
            assert (r.returncode==0)==ok and expected in r.stdout,(name,r.returncode,r.stdout,r.stderr)
            print(name,'OK')
        run('ignore HYBRID markers',new_pkg,device,'ok','DRY RUN OK: 1 142 0',True)
        device[0xa0000]=0;device[0xa1000]=0
        run('two MASHINA markers only',new_pkg,device,'ok','DRY RUN OK: 1 142 2',True)
        run('wrong target HYBRID',old_pkg,device,'ok','HYBRID TO MASHINA MISMATCH')
        run('wrong release identity',app.package('ok'),device,'ok','HYBRID TO MASHINA MISMATCH')
        stale=device.copy();stale[0xa2000:0xa2004]=b'FPS1'
        if clean_pool:
            run('stale project header included in clean set',new_pkg,stale,'ok','DRY RUN OK: 1 142 3',True)
        else:
            run('stale project header refused',new_pkg,stale,'ok','STALE MASHINA PROJECT MARKER')
        stale=device.copy();stale[0xd9000:0xd9004]=b'FPO1'
        if clean_pool:
            run('stale ownership witness included in clean set',new_pkg,stale,'ok','DRY RUN OK: 1 142 3',True)
            samples=device.copy()
            for addr in range(0xa0000,0xc0000,4096):
                samples[addr:addr+4]=b'\xf7'*4
            for addr in (0xd8000,0xd9000):samples[addr:addr+4]=b'\x1b'*4
            # Non-project areas are dirty but must not expand reset scope.
            for addr in (0x93000,0x9f000,0xc0000,0xd7000,0xda000,0xfc000,0xfe000,0xff000):
                samples[addr]=0
            run('foreign sample bytes including torn-magic lookalikes, exact 34-sector set',new_pkg,samples,'ok','DRY RUN OK: 1 142 34',True)
        else:
            run('stale ownership witness refused',new_pkg,stale,'ok','STALE MASHINA PROJECT MARKER')
        wrong=mashina+device[len(mashina):]
        run('same-family MASHINA rejected',new_pkg,wrong,'ok','HYBRID TO MASHINA MISMATCH')
        wrong=device.copy();wrong[0x40ff]^=1
        run('unknown current layout rejected',new_pkg,wrong,'ok','HYBRID TO MASHINA MISMATCH')
        run('MASHINA marker read error',new_pkg,device,'reset_io','DEVICE FLASH READ FAILED')
        run('changed package after validation',new_pkg,device,'mutate','FLASH.BIN CRC FAILED')
        run('changed planned sector',new_pkg,device,'mutate_sector','FLASH.BIN CRC FAILED')
        app.FLASH=0xa000
        run('wrong geometry',v11_package('ok'),device,'ok','HYBRID TO MASHINA MISMATCH')
        app.FLASH=0x93000
        def bad_tag(mode):
            raw=target(mode);raw[0x40ff]^=1;return raw
        app.make_flash=bad_tag
        run('exact target tag required',v11_package('ok'),device,'ok','HYBRID TO MASHINA MISMATCH')
    print('All',14 if clean_pool else 13,'cross-family plan tests passed')
if __name__=='__main__':main()
