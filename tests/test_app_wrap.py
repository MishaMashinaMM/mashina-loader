#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import binascii, struct, sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from make_loader_app import wrap, MAX

for n in (8, 17, MAX-8):
    body = bytes((i*17+11)&255 for i in range(n))
    image = wrap(body)
    assert image[:-8] == body and image[-8:-4] == b"APP1"
    assert struct.unpack("<HBB", image[-4:]) == (binascii.crc_hqx(body,0),1,1)
for n in (0,7,MAX-7,MAX+1):
    try:
        wrap(bytes(n))
    except ValueError:
        continue
    raise AssertionError(n)
print("APP1 packaging boundaries and trailer passed")
