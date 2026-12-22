#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Wrap the linked RAM installer as FM1 APP1. Also generate the exact-image
SHA-256 and size allowlist used only by the PC-started chain-test bootstrap."""
import binascii
import hashlib
from pathlib import Path
import struct
import sys

MAX = 0x8000

def wrap(body):
    if len(body) < 8 or len(body) + 8 > MAX:
        raise ValueError("loader body + APP1 trailer must be 16..32768 bytes")
    return body + b"APP1" + struct.pack("<HBB", binascii.crc_hqx(body, 0), 1, 1)

def main():
    body = Path(sys.argv[1]).read_bytes()
    image = wrap(body)
    digest = hashlib.sha256(image).digest()
    out = Path(sys.argv[2])
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(image)
    Path(sys.argv[3]).write_text(
        "/* Generated from the exact companion loader; do not edit. */\n"
        "static const uint32_t expected_app_size = %du;\n" % len(image)
        + "static const uint8_t expected_app_sha256[32] = {"
        + ",".join("0x%02x" % x for x in digest) + "};\n")
    print("LOADER.BIN: %d bytes (limit %d), SHA256 %s" %
          (len(image), MAX, digest.hex()))

if __name__ == "__main__":
    main()
