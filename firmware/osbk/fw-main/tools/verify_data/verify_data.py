#!/usr/bin/env python3
import os
import glob
import argparse
import requests
import pandas as pd
import matplotlib.pyplot as plt

# -----------------------------------------------------------------------------
# CONFIGURATION / ARGUMENTS (unchanged)
# -----------------------------------------------------------------------------
parser = argparse.ArgumentParser(
    description="Plot local CSV measurements vs. server data and report any missing uploads."
)
parser.add_argument(
    "--data-dir", "-d", default="./measurements",
    help="Directory containing your dataNNN.csv files (default: current dir)"
)
parser.add_argument(
    "--positions-file", "-p", default="positions.csv",
    help="positions.csv tracking upload progress"
)
parser.add_argument(
    "--param-uuid", "-u", required=True,
    help="The param.uuid to filter on when querying the REST API"
)
parser.add_argument(
    "--server-url", "-s",
    default="https://dn4.osbk.io/rest/data",
    help="Base URL of the REST endpoint"
)
parser.add_argument(
    "--page-size", type=int, default=1000,
    help="How many records to request per page"
)
args = parser.parse_args()


# -----------------------------------------------------------------------------
# 1) READ LOCAL CSV FILES
# -----------------------------------------------------------------------------
def read_local_data(data_dir: str) -> pd.DataFrame:
    pattern = os.path.join(data_dir, "data[0-9][0-9][0-9].csv")
    files = sorted(glob.glob(pattern))
    if not files:
        raise FileNotFoundError(f"No files matching {pattern}")

    dfs = []
    for fn in files:
        basename = os.path.basename(fn)               # e.g. "data012.csv"
        root, _ = os.path.splitext(basename)          # e.g. "data012"

        # read raw, strip spaces after commas
        df = pd.read_csv(fn, skipinitialspace=True)
        df.columns = df.columns.str.strip()           # clean header names

        # explicit datetime parse
        if "timestamp" not in df.columns:
            raise ValueError(f"'timestamp' column not found in {fn}")
        df["timestamp"] = pd.to_datetime(df["timestamp"], utc=True, errors="raise")

        # assign per‐file row index, and numeric file index
        df = df.reset_index(drop=True)
        df["row_idx"]  = df.index                     # 0,1,2,...
        df["file_idx"] = int(root.replace("data", ""))# e.g. 12 for "data012"
        df["__file__"] = basename
        df["source"]  = "local"
        dfs.append(df)

    return pd.concat(dfs, ignore_index=True)


# -----------------------------------------------------------------------------
# 2) FETCH SERVER DATA
# -----------------------------------------------------------------------------
def fetch_server_data(server_url: str, param_uuid: str, page_size: int) -> pd.DataFrame:
    page = 0
    all_records = []
    while True:
        resp = requests.get(
            server_url,
            params={
                "page": page,
                "size": page_size,
                "where": f"param.uuid=={param_uuid}"
            },
            headers={"Accept": "application/json"}
        )
        resp.raise_for_status()
        j = resp.json()
        content = j.get("content", [])
        if not content:
            break
        all_records.extend(content)
        page += 1
        if page >= j["page"]["totalPages"]:
            break

    server_df = pd.DataFrame([{
        "timestamp": rec["timestamp"],
        "nvalue": rec.get("nvalue"),
        "svalue": rec.get("svalue")
    } for rec in all_records])
    server_df["timestamp"] = pd.to_datetime(server_df["timestamp"], utc=True)
    server_df["source"] = "server"
    return server_df


# -----------------------------------------------------------------------------
# 3) READ POSITIONS FILE
# -----------------------------------------------------------------------------
def read_positions(positions_file: str):
    pos = pd.read_csv(positions_file, skipinitialspace=True)
    pos.columns = pos.columns.str.strip()
    if "new_data_st" not in pos.columns or "new_data_s" not in pos.columns:
        raise ValueError(f"positions.csv must have 'new_data_st' and 'new_data_s' columns")

    row = pos.iloc[0]
    file_root  = str(row["new_data_st"]).strip().replace(".csv","")  # e.g. "data000"
    file_idx   = int(file_root.replace("data",""))                 # e.g. 0
    row_marker = int(row["new_data_s"])

    return file_root + ".csv", file_idx, row_marker


# -----------------------------------------------------------------------------
# 4) COMPARE & REPORT MISSING
# -----------------------------------------------------------------------------
def report_missing(local: pd.DataFrame, server: pd.DataFrame):
    missing = local.loc[~local["timestamp"].isin(server["timestamp"])]
    if missing.empty:
        print("✅ All local measurements are present on the server.")
    else:
        print("⚠️  Missing measurements on server:")
        print(missing[["__file__", "timestamp", "id", "nvalue"]].to_string(index=False))


# -----------------------------------------------------------------------------
# 5) PLOT LOCAL VS SERVER
# -----------------------------------------------------------------------------
def plot_comparison(local: pd.DataFrame, server: pd.DataFrame, marker_ts=None):
    plt.figure()
    plt.plot(local["timestamp"], local["nvalue"], label="local", linestyle="", marker="o")
    plt.plot(server["timestamp"], server["nvalue"], label="server", linestyle="", marker="x")
    # draw a vertical line at the new-data-start
    if marker_ts is not None:
        plt.axvline(marker_ts, linestyle="--", linewidth=1.5, label="new_data_start")
    plt.xlabel("Time")
    plt.ylabel("nvalue")
    plt.title("Local vs. Server nvalue Over Time")
    plt.legend()
    plt.tight_layout()
    plt.show()


# -----------------------------------------------------------------------------
# MAIN
# -----------------------------------------------------------------------------
def main():
    print("Reading local CSV files…")
    local_df = read_local_data(args.data_dir)

    print(f"Fetching server data for param.uuid={args.param_uuid}…")
    server_df = fetch_server_data(args.server_url, args.param_uuid, args.page_size)

    # --- new: only check up to the pointer in positions.csv ---
    marker_file, marker_idx, row_marker = read_positions(os.path.join(args.data_dir, args.positions_file))
    print(f"Checking only up to {marker_file} row {row_marker}…")
    to_check = local_df.loc[
        (local_df["file_idx"] < marker_idx) |
        ((local_df["file_idx"] == marker_idx) & (local_df["row_idx"] < row_marker))
    ]

    print("Checking for missing measurements…")
    report_missing(to_check, server_df)

    # compute the timestamp at the marker
    row = local_df.loc[
        (local_df["file_idx"] == marker_idx) &
        (local_df["row_idx"] == row_marker)
    ]
    marker_ts = None
    if not row.empty:
        marker_ts = row["timestamp"].iloc[0]

    print("Plotting full comparison with new-data-start marker…")
    plot_comparison(local_df, server_df, marker_ts=marker_ts)


if __name__ == "__main__":
    main()
