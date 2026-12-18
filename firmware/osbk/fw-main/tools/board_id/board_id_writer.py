#!/usr/bin/env python3
"""
write_board_id.py
Write board_id to NVS partition on ESP32 devices
example usage: (variant: m2, version: 1.1, batch: 0)
    python3 tools/board_id/board_id_writer.py m2 1 1 0 /dev/ttyUSB0
"""
from __future__ import annotations
import os, sys, subprocess, tempfile, csv as _csv, importlib
from pathlib import Path

# ── configuration ─────────────────────────────────────────────────────────────
VENV_DIR   = Path(__file__).with_name(".venv")
REQUIRES   = ["esp-idf-nvs-partition-gen>=0.2.0", "esptool>=4.7.0"]
NVS_OFFSET = "0x9000"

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


def _ensure(mod: str, spec: str) -> object:
    try:
        return importlib.import_module(mod)
    except ModuleNotFoundError:
        subprocess.check_call([PY, "-m", "pip", "install", spec])
        importlib.invalidate_caches()
        return importlib.import_module(mod)

esptool = _ensure("esptool", "esptool>=4.7.0")

# ── helpers ───────────────────────────────────────────────────────────────────
def _generate_board_id_bin(csv_dir: Path, variant: str, minor: str, fix: str, batch: str) -> Path:
    """Create CSV → call nvs_partition_gen CLI → returns path to binary in *csv_dir*."""
    csv_path = csv_dir / "board_id.csv"
    bin_path = csv_dir / "board_id.bin"

    with csv_path.open("w", newline="") as f:
        wr = _csv.writer(f)
        wr.writerow(["key", "type", "encoding", "value"])
        wr.writerow(["board_id", "namespace", "", ""])
        wr.writerow(["variant", "data", "string", variant])
        wr.writerow(["version_minor", "data", "u32", minor])
        wr.writerow(["version_fix", "data", "u32", fix])
        wr.writerow(["batch", "data", "u32", batch])

    # Use venv python explicitly
    subprocess.check_call([
        PY, "-m", "esp_idf_nvs_partition_gen",
        "generate", str(csv_path), str(bin_path), "0x5000"
    ])
    return bin_path

# ── main ──────────────────────────────────────────────────────────────────────
def main() -> None:
    if len(sys.argv) < 6:
        print("Usage: write_board_id.py <VARIANT> <VER_MINOR> <VER_FIX> <BATCH> <serial_port>")
        sys.exit(1)

    variant, minor, fix, batch, serial = sys.argv[1:6]

    # single temp directory for CSV *and* binary – nothing written to project tree
    with tempfile.TemporaryDirectory() as td:
        td_path = Path(td)
        bin_path = _generate_board_id_bin(td_path, variant, minor, fix, batch)

        # peek at first 16 bytes just for user feedback
        with open(bin_path, "rb") as f:
            print(f"Generated NVS binary for board_id '{variant}_{minor}_{fix}_{batch}': {f.read(16)}…")

        esptool.main([
            "--chip", "auto",
            "--port", serial,
            "--baud", "460800",
            "write_flash", NVS_OFFSET, str(bin_path)
        ])

    print(f"✅ board_id '{variant}_{minor}_{fix}_{batch}' written to NVS @ {NVS_OFFSET}")

# ── entrypoint ────────────────────────────────────────────────────────────────
if __name__ == "__main__":
    main()
