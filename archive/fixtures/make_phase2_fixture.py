#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Generate a max-size, exact-allowlisted, harmless Phase 2 stage-2 fixture."""
from pathlib import Path
import binascii
import hashlib
import struct
import sys

code = Path(sys.argv[1]).read_bytes()
assert 0 < len(code) <= 256
body = code + hashlib.shake_256(b'MASHINA LOADER phase-2 fixture v1' + code).digest(32760-len(code))
image = body + b'STG2' + struct.pack('<HBB', binascii.crc_hqx(body, 0), 1, 1)
assert len(image) == 32768
out = Path(sys.argv[2])
out.parent.mkdir(parents=True, exist_ok=True)
out.write_bytes(image)
Path(sys.argv[3]).write_text(
    '/* Generated exact allowlist. Do not edit. */\nstatic const uint8_t expected_stage2[32768]={\n'
    + ',\n'.join(','.join(f'0x{x:02x}' for x in image[i:i+16]) for i in range(0,len(image),16))
    + '\n};\n'
)
print('LOADER.BIN:', len(image), 'bytes, SHA256', hashlib.sha256(image).hexdigest())
