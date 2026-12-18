#!/usr/bin/env python3
"""
usage: board_id_writer.py <variant> <version_minor> <version_fix> <batch> [--port <port>]
"""


import argparse, json, sys, time, os, subprocess
from pathlib import Path

# ── configuration ─────────────────────────────────────────────────────────────
VENV_DIR   = Path(__file__).with_name(".venv")
REQUIRES   = ["pyserial>=3.5.0"]

# ── bootstrap / reuse venv ────────────────────────────────────────────────────
def _venv_python(venv: Path) -> Path:
    return venv / ("Scripts" if os.name == "nt" else "bin") / ("python.exe" if os.name == "nt" else "python")

venv_python = _venv_python(VENV_DIR)

# Create venv if needed
if not venv_python.exists():
    subprocess.check_call([sys.executable, "-m", "venv", str(VENV_DIR)])
    subprocess.check_call([str(venv_python), "-m", "pip", "install", "--upgrade", "pip"])

# Always install requirements into the venv (using venv python)
subprocess.check_call([str(venv_python), "-m", "pip", "install", "--quiet", "--disable-pip-version-check", *REQUIRES])

# Don't compare resolved executables (venv python may be a symlink to /usr/bin/python).
# Instead, check whether we're running with the venv's sys.prefix.
if Path(sys.prefix).resolve() != VENV_DIR.resolve():
    if os.name == "nt":
        # Windows: run the venv python as a child process and wait (prevents mid-output prompt)
        raise SystemExit(subprocess.call([str(venv_python), *sys.argv]))
    else:
        # Unix: real exec replacement
        os.execv(str(venv_python), [str(venv_python)] + sys.argv)

# ── deps available – import what we need ──────────────────────────────────────
# Now we're definitely running "inside" the venv.
PY = str(venv_python)  # use this for subprocess calls to be explicit

import serial
from serial.tools import list_ports

# --- control bytes used by MicroPython ----------------------------------------
CTRL_A = b"\x01"      # enter raw-REPL
CTRL_B = b"\x02"      # exit  raw-REPL
CTRL_C = b"\x03"      # interrupt
CTRL_D = b"\x04"      # execute (end-of-script in raw-REPL)
RAW_PROMPT = b"raw REPL; CTRL-B to exit\r\n>"

# --- helpers ------------------------------------------------------------------
def autodetect_port() -> str:
    """Return the first CDC port whose VID matches Raspberry Pi Ltd (0x2E8A)."""
    for p in list_ports.comports():
        if p.vid == 0x2E8A:          # RP2040 family
            return p.device
    raise RuntimeError("No RP2040 port found – use --port.")

def read_until(ser: serial.Serial, token: bytes, timeout=2.0):
    buf, end = b"", time.time() + timeout
    while time.time() < end:
        buf += ser.read(ser.in_waiting or 1)
        if token in buf:
            return
    raise TimeoutError(f"Timeout waiting for {token!r}")

def push_json(ser: serial.Serial, payload: dict):
    """Write *payload* as board_id.json on the device via raw-REPL."""
    ser.write(CTRL_C * 2)             # break out of anything already running
    ser.reset_input_buffer()
    ser.write(CTRL_A)                 # enter raw-REPL
    read_until(ser, RAW_PROMPT)

    code = (
        "import ujson as json\n"
        f"data={json.dumps(payload)}\n"
        "with open('board_id.json','w') as f:\n"
        "    json.dump(data, f)\n"
        "print('OK')\n"
    )
    ser.write(code.encode() + CTRL_D)   # send script + execute
    read_until(ser, b"OK")
    ser.write(CTRL_B)                   # back to friendly-REPL

# --- CLI ----------------------------------------------------------------------
parser = argparse.ArgumentParser(
    description="Generate board_id.json directly on a MicroPython-flashed RP2040"
)
parser.add_argument("variant")
parser.add_argument("version_minor", type=int)
parser.add_argument("version_fix",  type=int)
parser.add_argument("batch")
parser.add_argument("--port", help="Serial/USB port (auto if omitted)")
args = parser.parse_args()

port = args.port or autodetect_port()
payload = {
    "variant": str(args.variant),
    "version_minor": int(args.version_minor),
    "version_fix": int(args.version_fix),
    "batch": int(args.batch),
}

try:
    with serial.Serial(port, 115200, timeout=0.1) as ser:
        push_json(ser, payload)
    print("✅ board_id.json written successfully.")
except Exception as e:
    sys.exit(f"🛑 {e}")
