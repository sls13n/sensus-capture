"""Check the inventory against sensus-dump metadata and actual sizes, without copying images."""

import argparse
import importlib.util
import os
from pathlib import Path
import zlib


def check_set(folder, restore):
    inventory = (folder / "capture.txt").read_bytes()
    header, *rows = inventory.decode("ascii").splitlines()
    if header != "SENSUS-CAPTURE-1 ihu-3.0":
        raise ValueError(f"{folder}: missing IHU-3.0 header")
    mode, extents, _ = restore.parse_manifest(folder)
    if mode != "parts" or len(extents) != 26 or len(rows) != len(extents) + 2:
        raise ValueError(f"{folder}: incomplete part list")
    metadata = (folder / "emmc.txt").read_bytes()
    expected = [(folder / "nor-full.bin", 8 * 1024**2, None),
                *extents,
                (folder / "emmc.txt", len(metadata), zlib.crc32(metadata))]
    for row, (path, size, checksum) in zip(rows, expected):
        crc, count, leaf = row.split()
        if path.name != leaf or int(count) != size or path.stat().st_size != size:
            raise ValueError(f"Incorrect name or length for {path}")
        if checksum is not None and int(crc, 16) != checksum:
            raise ValueError(f"CRC mismatch between manifests for {path}")
    print(f"{folder} has NOR, {len(extents)} eMMC parts covering "
          f"{sum(x[1] for x in extents):,} bytes and matching metadata.")
    return inventory


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folders", type=Path, nargs="+")
    args = parser.parse_args()
    default = Path(__file__).resolve().parents[2] / "sensus-dump"
    dump = Path(os.environ.get("SENSUS_DUMP", default))
    spec = importlib.util.spec_from_file_location("restore", dump / "ihu-3.0/emmc-dump/restore.py")
    restore = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(restore)
    if len({check_set(folder, restore) for folder in args.folders}) != 1:
        raise SystemExit("Capture inventories differ")
