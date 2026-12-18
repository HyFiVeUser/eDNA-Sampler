#!/usr/bin/env python3
"""
Tiny esp32 flasher that reads flash-manifest.json and calls esptool.
Usage: python flash_manifest.py [--manifest flash-manifest.json] [--port /dev/ttyUSB0] [--baud 460800]
"""
import json, subprocess, sys, argparse
from pathlib import Path
import os.path

argParser = argparse.ArgumentParser()
argParser.add_argument("--path", "-m", default=Path(__file__).resolve().parent, help="Path to flash-manifest.json and all images (default to this script's directory)")
argParser.add_argument("--port", "-p", default=None)
argParser.add_argument("--baud", "-b", type=int, default=None)
args = argParser.parse_args()

# offer to install esptool if missing (keeps script short)
try:
    import esptool  # quick availability check
except Exception:
    if sys.stdin.isatty() and input("esptool not found. Install with pip now? [Y/n]: ").strip().lower() in ("", "y", "yes"):
        subprocess.run([sys.executable, "-m", "pip", "install", "esptool"], check=False)
    else:
        print("Please install esptool (python3 -m pip install esptool) and re-run."); sys.exit(1)

if not os.path.isfile(args.path / "flash-manifest.json"):
    print(f"error: manifest not found at {args.path / 'flash-manifest.json'}", file=sys.stderr)
    sys.exit(2)

manifest = json.load(open(args.path / "flash-manifest.json", "r"))
chip = manifest["chip"]
images = manifest["images"]

cmd = [sys.executable, "-m", "esptool", "--chip", chip]
if args.port: cmd += ["--port", args.port]
if args.baud: cmd += ["--baud", str(args.baud)]
cmd += ["write_flash"]

for image in images:
    if not os.path.isfile(args.path / image["path"]):
        print(f"error: image not found at {args.path / image['path']}", file=sys.stderr)
        sys.exit(2)
    cmd += [image["offset"], image["path"]]

print("Running:", " ".join(cmd))
subprocess.run(cmd)
