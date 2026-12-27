#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Make a known 2 KiB proof file and matching exact-byte allowlist for this build."""
from pathlib import Path
import hashlib
import sys
code=Path(sys.argv[1]).read_bytes()
if not 0<len(code)<=256:
    raise SystemExit('Unexpected fixture code size')
# Distinct chunks make fragmented-sector / multicluster reads observable.
body=code+hashlib.shake_256(b'MASHINA LOADER phase-1 fixture v1'+code).digest(2048-len(code))
out=Path(sys.argv[2]); out.parent.mkdir(parents=True,exist_ok=True); out.write_bytes(body)
header=Path(sys.argv[3]); header.write_text('/* Generated. Do not edit. */\nstatic const uint8_t expected_fixture[2048]={\n'+',\n'.join(','.join(f'0x{x:02x}' for x in body[i:i+16]) for i in range(0,len(body),16))+'\n};\n')
print('PROBE.BIN:',len(body),'bytes, SHA256',hashlib.sha256(body).hexdigest())
