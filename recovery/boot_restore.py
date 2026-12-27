"""Explicit, same-unit boot-head restore via the dedicated XIAO recovery build.

Default is read-only. Never restores app/settings/reserved sectors. The two
reference dumps must have been made from this physical FM1 before boot changes.
Keep COM console continuously drained. Use the ordinary Transporter for other
tasks. This helper is NOT an FM1 firmware installer.
"""
from pathlib import Path
import argparse
import hashlib
import sys
import zlib

FLASH = 0x100000
BOOT = 0x4000
SECTOR = 0x1000
LOADER_SHA256 = "d41da6126760c9d66660bcc0cac8d27d221806c5e369a8036921efe68dca5376"
SUPPORTED_INFO = "OK key=980F type=3 id=856014"

def sha(data):
    return hashlib.sha256(data).hexdigest()

def full(data):
    if len(data) != FLASH:
        raise ValueError(f"Expected {FLASH} bytes, got {len(data)}")
    return data

def reference(a, b):
    if full(a) != full(b):
        raise ValueError("Reference backups are not byte-identical")
    if a[:BOOT] == b"\xff" * BOOT or a[:BOOT] == b"\0" * BOOT:
        raise ValueError("Reference boot head is blank")
    return a

def plan(ref, current, repeat):
    if full(current) != full(repeat):
        raise ValueError("Current flash reads differ")
    if full(ref)[BOOT:] != current[BOOT:]:
        raise ValueError("Non-boot data differs from the reference; refusing this restore")
    # Header/ROM entry sector is last. No write to any app/reserved sector.
    return [a for a in (0x1000, 0x2000, 0x3000, 0)
            if current[a:a+SECTOR] != ref[a:a+SECTOR]]

def write_sector(s, addr, data):
    if addr not in range(0, BOOT, SECTOR) or len(data) != SECTOR:
        raise ValueError("Boot sector bounds")
    s.reset_input_buffer()
    s.write(f"bsec {addr:#x} {zlib.crc32(data) & 0xffffffff:08X}\n".encode() + data)
    s.timeout = 30
    return s.readline().decode(errors="replace").strip()

def restore(args):
    import fm1t
    ref = reference(Path(args.backup).read_bytes(), Path(args.second_backup).read_bytes())
    loader = Path(args.loader).read_bytes()
    if len(loader) != 24064 or sha(loader) != LOADER_SHA256:
        raise ValueError("Unexpected WL82 RAM loader")
    if Path(args.save_current).exists():
        raise ValueError("Current backup path already exists; pick a new path")
    with fm1t.find_port(args.port) as s:
        st = fm1t.status(s)
        if st.get("boot_restore") != "1":
            raise ValueError("Dedicated boot-only Transporter firmware required")
        if st.get("uboot") != "1":
            raise ValueError("ROM UBOOT not ready; no soft-key fallback")
        if st.get("loader") != "1":
            fm1t.upload_loader(s, args.loader)
        if fm1t.request(s, "info") != SUPPORTED_INFO:
            raise ValueError("Unsupported device key/type/flash; only tested old-chip FM1 recovery profile")
        print("Reading full flash twice; no FM1 writes")
        before = full(fm1t.read_flash(s, 0, FLASH))
        repeated = full(fm1t.read_flash(s, 0, FLASH))
        todo = plan(ref, before, repeated)
        with Path(args.save_current).open("xb") as f:
            f.write(before)
        if Path(args.save_current).read_bytes() != before:
            raise ValueError("Saved current backup readback differs")
        print("Current SHA256:", sha(before))
        print("Reference SHA256:", sha(ref))
        print("Non-boot bytes match reference EXACTLY")
        print("Boot sectors to restore:", " ".join(f"{x:06X}" for x in todo) or "none")
        if not todo:
            print("BOOT ALREADY MATCHES - NO FM1 FLASH WRITES")
            return
        if not args.apply:
            print("PLAN ONLY - NO FM1 FLASH WRITES")
            return
        print("Only the boot head will be erased/programmed. Confirm these are this unit's own backups.")
        if input("Type RESTORE BOOT to continue: ") != "RESTORE BOOT":
            print("Cancelled - no FM1 flash writes")
            return
        if fm1t.status(s).get("boot_restore") != "1" or fm1t.request(s, "info") != SUPPORTED_INFO:
            raise ValueError("Device changed during confirmation")
        if fm1t.read_flash(s, 0, FLASH) != before:
            raise ValueError("Current flash changed during confirmation")
        for addr in todo:
            if write_sector(s, addr, ref[addr:addr+SECTOR]) != "OK":
                raise RuntimeError(f"RESTORE STOPPED at {addr:06X}; do not boot or retry blindly")
            print(f"Verified sector {addr:06X}")
        if fm1t.read_flash(s, 0, FLASH) != ref:
            raise RuntimeError("RESTORE STOPPED: final full-flash mismatch; do not boot")
        print("BOOT RESTORE OK - FULL 1 MiB MATCH")

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--port", required=True)
    p.add_argument("--loader", required=True)
    p.add_argument("--backup", required=True)
    p.add_argument("--second-backup", required=True)
    p.add_argument("--save-current", required=True)
    p.add_argument("--apply", action="store_true", help="Explicit boot restore; defaults to plan only")
    try:
        restore(p.parse_args())
    except (OSError, ValueError, RuntimeError) as e:
        print(f"STOP: {e}", file=sys.stderr)
        return 1
    return 0

if __name__ == "__main__":
    sys.exit(main())
