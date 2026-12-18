#!/usr/bin/env python3
"""
Generate fake measurement files in fixed-width CSV format for testing.

Example:
    python gen_measurements.py --interval 60 --total 1000 --transmitted 123 --id 01 --seed 42
"""

import os
import shutil
import argparse
import random
from datetime import datetime, timedelta, timezone
from pathlib import Path

# -----------------------------
# CONFIGURABLE DEFAULT CONSTANTS
# -----------------------------
DEFAULT_INTERVAL = 60         # seconds between measurements
DEFAULT_TOTAL = 24000          # total number of measurements to generate
DEFAULT_TRANSMITTED = 0       # how many measurements have already been transmitted
DEFAULT_ID = "01"             # id field
DEFAULT_SEED = None           # random seed (None = random)
MEASURE_DIR_NAME = "measurements"
# Max file size: 4 GiB - 1 byte
MAX_FILE_BYTES = 4 * 1024**3 - 1  # 4294967295
# -----------------------------

# Base directory = location of this script (not working directory)
SCRIPT_DIR = Path(__file__).resolve().parent
MEASURE_DIR = SCRIPT_DIR / MEASURE_DIR_NAME

# Fixed widths for the columns (matching the example)
DATA_COL_WIDTHS = {
    "timestamp": 27,
    "id": 5,
    "lat": 12,
    "lng": 13,
    "nvalue": 20,
    "svalue": 128,
}


def _make_data_header() -> str:
    parts = [
        "timestamp".ljust(DATA_COL_WIDTHS["timestamp"]),
        "id".ljust(DATA_COL_WIDTHS["id"]),
        "lat".ljust(DATA_COL_WIDTHS["lat"]),
        "lng".ljust(DATA_COL_WIDTHS["lng"]),
        "nvalue".ljust(DATA_COL_WIDTHS["nvalue"]),
        "svalue".ljust(DATA_COL_WIDTHS["svalue"]),
    ]
    return ",".join(parts)


DATA_HEADER = _make_data_header()

POS_WIDTHS = (11, 11, 10)
POS_HEADER = "current_fil,new_data_st,new_data_s"


def format_data_record(ts_iso: str, id_str: str, nvalue: int) -> str:
    parts = [
        ts_iso.ljust(DATA_COL_WIDTHS["timestamp"]),
        id_str.ljust(DATA_COL_WIDTHS["id"]),
        "".ljust(DATA_COL_WIDTHS["lat"]),
        "".ljust(DATA_COL_WIDTHS["lng"]),
        str(nvalue).ljust(DATA_COL_WIDTHS["nvalue"]),
        "".ljust(DATA_COL_WIDTHS["svalue"]),
    ]
    return ",".join(parts) + "\n"


def format_positions_line(current_file: str, new_data_file: str, new_data_record_index: int) -> str:
    a = current_file.ljust(POS_WIDTHS[0])
    b = new_data_file.ljust(POS_WIDTHS[1])
    c = str(new_data_record_index).ljust(POS_WIDTHS[2])
    return f"{a},{b},{c}\n"


def next_data_filename(index: int) -> str:
    return f"data{index:03d}.csv"


def next_data_name_noext(index: int) -> str:
    return f"data{index:03d}"


def clean_destination():
    """Remove the measurements directory if it exists, then recreate it empty."""
    if MEASURE_DIR.exists():
        shutil.rmtree(MEASURE_DIR)
    MEASURE_DIR.mkdir(parents=True, exist_ok=True)


def write_measurements(interval_s: int, total: int, transmitted: int, id_str: str, seed=None):
    if seed is not None:
        random.seed(seed)

    # clean destination
    clean_destination()

    file_index = 0
    current_fname = next_data_filename(file_index)
    current_path = MEASURE_DIR / current_fname

    file_records = []
    f = open(current_path, "wb")
    header_line = DATA_HEADER + "\n"
    f.write(header_line.encode("utf-8"))
    cur_file_bytes = len(header_line.encode("utf-8"))
    cur_file_record_count = 0

    # timestamps end right before now (in UTC)
    now_utc = datetime.now(timezone.utc)
    start_time = now_utc - timedelta(seconds=interval_s * total)

    for i in range(total):
        ts = start_time + timedelta(seconds=i * interval_s)
        ts_iso = ts.strftime("%Y-%m-%dT%H:%M:%S.000Z")
        nvalue = random.randint(0, 999)
        line = format_data_record(ts_iso, id_str, nvalue)
        line_bytes = line.encode("utf-8")
        line_len = len(line_bytes)

        if cur_file_bytes + line_len > MAX_FILE_BYTES:
            f.close()
            file_records.append((current_fname, cur_file_record_count))
            file_index += 1
            current_fname = next_data_filename(file_index)
            current_path = MEASURE_DIR / current_fname
            f = open(current_path, "wb")
            header_line = DATA_HEADER + "\n"
            f.write(header_line.encode("utf-8"))
            cur_file_bytes = len(header_line.encode("utf-8"))
            cur_file_record_count = 0

        f.write(line_bytes)
        cur_file_bytes += line_len
        cur_file_record_count += 1

    f.close()
    file_records.append((current_fname, cur_file_record_count))

    prefix = []
    running = 0
    for fname, cnt in file_records:
        prefix.append((fname, running, cnt))
        running += cnt

    if transmitted < 0:
        transmitted = 0
    if transmitted >= total:
        last_fname, last_cnt = file_records[-1]
        new_data_file_with_ext = last_fname
        new_data_index = last_cnt
    else:
        target = transmitted
        for fname, start_idx, cnt in prefix:
            if start_idx <= target < start_idx + cnt:
                new_data_file_with_ext = fname
                new_data_index = target - start_idx
                break
        else:
            new_data_file_with_ext = file_records[-1][0]
            new_data_index = 0

    pos_path = MEASURE_DIR / "positions.csv"
    current_file_noext = next_data_name_noext(len(file_records) - 1)
    new_data_file_noext = os.path.splitext(new_data_file_with_ext)[0]

    with open(pos_path, "w", encoding="utf-8", newline="\n") as pf:
        pf.write(POS_HEADER + "\n")
        pf.write(format_positions_line(current_file_noext, new_data_file_noext, new_data_index))

    print("Generated measurement files in:", MEASURE_DIR)
    print("Files created (filename, record_count):")
    for fname, cnt in file_records:
        print(f"  {fname}  -> {cnt} records")
    print("positions.csv written with:")
    print(f"  current_fil = {current_file_noext}")
    print(f"  new_data_st = {new_data_file_noext}")
    print(f"  new_data_s  = {new_data_index}")


def main():
    p = argparse.ArgumentParser(description="Generate fixed-width measurement CSV files for testing.")
    p.add_argument("--interval", type=int, default=DEFAULT_INTERVAL, help=f"measurement interval in seconds (default {DEFAULT_INTERVAL})")
    p.add_argument("--total", type=int, default=DEFAULT_TOTAL, help=f"total number of measurements to generate (default {DEFAULT_TOTAL})")
    p.add_argument("--transmitted", type=int, default=DEFAULT_TRANSMITTED, help=f"how many measurements have already been transmitted (default {DEFAULT_TRANSMITTED})")
    p.add_argument("--id", type=str, default=DEFAULT_ID, help=f"id field to write (default '{DEFAULT_ID}')")
    p.add_argument("--seed", type=int, default=DEFAULT_SEED, help="random seed (optional)")
    args = p.parse_args()

    write_measurements(interval_s=args.interval, total=args.total, transmitted=args.transmitted, id_str=args.id, seed=args.seed)


if __name__ == "__main__":
    main()