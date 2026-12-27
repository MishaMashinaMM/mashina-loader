#!/usr/bin/env python3
"""Package the exact, hardware-tested resident and USB stage binaries; no rebuild or publish."""
import argparse
import hashlib
import json
from pathlib import Path
import zipfile

TESTED_COMMIT = "e6ef90b6c0ba135f4c32b20b6f65bc9ee645e553"
UPSTREAM_COMMIT = "6e6aeaa62cda3bcb8dc6487d684b00c6f480379f"
STAGE_COMMIT = "15f15340c7a858fb55f81aaf825b7bf388827dfd"
VERSION = "v0.1.0"
PUBLIC_BOOT_NAME = "MASHINA-LOADER.boot"
BOOT_NAME = "mashina-loader-p10-resident-EXPERIMENTAL.boot"
EXPECTED = {
    BOOT_NAME: "6dc3dd59edbad126deeb145b2cc84ca0294ac0550673ff2cdb0029d5aa9262ac",
    "LOADER/LOADER.BIN": "c73564453c519e2666f0ed381759e6c5d57cb650fe3d154029b675c9ea2a5228",
}
ROOT = Path(__file__).resolve().parents[1]

def sha(data):
    return hashlib.sha256(data).hexdigest()

def package(artifact, stage, dist):
    artifact, stage, dist = Path(artifact), Path(stage), Path(dist)
    if (stage / "SOURCE-COMMIT.txt").read_text().strip() != STAGE_COMMIT:
        raise ValueError("Unexpected USB-stage source commit")
    if (artifact / "SOURCE-COMMIT.txt").read_text().strip() != TESTED_COMMIT:
        raise ValueError("Unexpected tested source commit")
    if (artifact / "UPSTREAM-COMMIT.txt").read_text().strip() != UPSTREAM_COMMIT:
        raise ValueError("Unexpected pinned upstream revision")
    base = json.loads((artifact / "BASELINE.json").read_text())
    cand = json.loads((artifact / "CANDIDATE.json").read_text())
    if (base["stage0_code_sha256"] != cand["stage0_code_sha256"]
            or cand["payload_bytes"] != 15664):
        raise ValueError("Stage-0 or size gate mismatch")
    payloads = {}
    for filename, expected in EXPECTED.items():
        data = ((artifact if filename == BOOT_NAME else stage) / filename).read_bytes()
        if sha(data) != expected:
            raise ValueError(f"Hardware-tested SHA256 mismatch: {filename}")
        payloads[filename] = data
    if len(payloads[BOOT_NAME]) != 15680 or not 16 <= len(payloads["LOADER/LOADER.BIN"]) <= 32768:
        raise ValueError("Unexpected binary length")
    files = {
        "PC/" + PUBLIC_BOOT_NAME: payloads[BOOT_NAME],
        "USB/LOADER/LOADER.BIN": payloads["LOADER/LOADER.BIN"],
        "USB/FIRMWARE/PLACE_FWSC_FILES_HERE.txt": b"Copy compatible FM1 .fwsc packages into this folder.\n",
        "SHA256SUMS.txt": "".join(
            f"{EXPECTED[k]}  {dest}\n" for k, dest in (
                (BOOT_NAME, "PC/" + PUBLIC_BOOT_NAME),
                ("LOADER/LOADER.BIN", "USB/LOADER/LOADER.BIN"))
        ).encode(),
        "START-HERE.md": (ROOT / "release/START-HERE.md").read_bytes(),
        "LICENSE-MASHINA-LOADER.txt": (artifact / "MASHINA-LOADER-LICENSE.txt").read_bytes(),
        "LICENSE-M-BOOTLOADER.txt": (artifact / "M-BOOTLOADER-LICENSE.txt").read_bytes(),
    }
    for path in ("INSTALLATION.md", "USER_MANUAL.md", "RELEASE_NOTES.md", "TESTING_RESIDENT_BOOT.md"):
        files["docs/" + path] = (ROOT / "docs" / path).read_bytes()
    files["recovery/README.md"] = (ROOT / "recovery/README.md").read_bytes()
    for path in ("SOURCE-COMMIT.txt", "UPSTREAM-COMMIT.txt", "BASELINE.json", "CANDIDATE.json"):
        files["provenance/" + path] = (artifact / path).read_bytes()
    files["provenance/USB-STAGE-SOURCE-COMMIT.txt"] = (stage / "SOURCE-COMMIT.txt").read_bytes()
    files["provenance/USB-STAGE-SHA256SUMS.txt"] = (stage / "SHA256SUMS").read_bytes()
    dist.mkdir(parents=True, exist_ok=True)
    name = "MASHINA-LOADER-" + VERSION + ".zip"
    output = dist / name
    with zipfile.ZipFile(output, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for filename, data in sorted(files.items()):
            info = zipfile.ZipInfo(filename, (2026, 12, 27, 0, 0, 0))
            info.external_attr = 0o100644 << 16
            z.writestr(info, data, compress_type=zipfile.ZIP_DEFLATED)
    with zipfile.ZipFile(output) as z:
        if z.testzip() or set(z.namelist()) != set(files):
            raise ValueError("Package ZIP verification failed")
        for filename, data in files.items():
            if z.read(filename) != data:
                raise ValueError(f"Readback mismatch: {filename}")
    print(f"{name}: SHA256 {sha(output.read_bytes())}")
    print("Both packaged binaries match the physical test exactly.")

if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("artifact", type=Path)
    p.add_argument("stage", type=Path)
    p.add_argument("dist", type=Path)
    a = p.parse_args()
    package(a.artifact, a.stage, a.dist)
