"""Patch exactly the tested upstream Transporter v0.1.0 into a boot-only variant."""
from pathlib import Path
import sys

def change(path, pairs):
    data = path.read_text(encoding="utf-8")
    for old, new in pairs:
        if data.count(old) != 1:
            raise SystemExit(f"Unexpected upstream {path}: {old!r}")
        data = data.replace(old, new)
    path.write_text(data, encoding="utf-8")

def prepare(root):
    change(root / "src/jieli_uboot.h", [
        ("#define JL_WRITE_MIN 0x4000", "#define JL_WRITE_MIN 0"),
        ("#define JL_WRITE_END 0x93000", "#define JL_WRITE_END 0x4000"),
    ])
    change(root / "src/transporter_proto.c", [
        ('!strncmp(rx_line, "wsec ", 5)', '!strncmp(rx_line, "bsec ", 5)'),
        ('!strcmp(argv[0], "wsec") && argc == 3', '!strcmp(argv[0], "bsec") && argc == 3'),
        ('OK uboot=%d v15=%d loader=%d loader_running=%d', 'OK uboot=%d v15=%d loader=%d loader_running=%d boot_restore=1'),
    ])
    # No ordinary wsec operation is accepted. Both the protocol dispatcher
    # and the underlying NOR erase/program routine retain their range checks.
    for name in ("jieli_uboot.c", "transporter_proto.c"):
        data = (root / "src" / name).read_text(encoding="utf-8")
        assert "addr < JL_WRITE_MIN || addr >= JL_WRITE_END || (addr % JL_SECTOR_SIZE)" in data

if __name__ == "__main__":
    prepare(Path(sys.argv[1]))
