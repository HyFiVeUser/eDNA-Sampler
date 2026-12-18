#!/usr/bin/env python3

import argparse
import json
import subprocess
import sys
from pathlib import Path


def main() -> int:
    ap = argparse.ArgumentParser(description="Merge ESP32 images using flash-manifest.json (manifest-only).")
    ap.add_argument("--working-dir", required=False, help="working dir with all binaries and flash-manifest.json - defaults to the shells working directory")
    ap.add_argument("--out", required=True, help="Output .bin path")
    args = ap.parse_args()

    if args.working_dir:
        working_dir = Path(args.working_dir).resolve()
    else:
        working_dir = Path.cwd()

    manifest_path = working_dir / "flash-manifest.json"
    if not manifest_path.is_file():
        print(f"error: manifest not found at {manifest_path}", file=sys.stderr)
        return 2

    data = json.loads(manifest_path.read_text(encoding="utf-8"))
    images = data.get("images") or []
    if not images:
        print("error: manifest contains no images", file=sys.stderr)
        return 2

    chip = data.get("chip", "esp32")
    out_path = Path(args.out)
    out_path.parent.mkdir(parents=True, exist_ok=True)

    # esptool merge_bin <offset1> <file1> <offset2> <file2> ...
    cmd = ["esptool", "--chip", chip, "merge-bin", "--output", str(out_path)]
    for item in images:
        cmd += [str(item["offset"]), str(working_dir / item["path"])]

    print("esptool command:", " ".join(cmd))
    subprocess.run(cmd, check=True)
    print(f"Merged factory image written to: {out_path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
