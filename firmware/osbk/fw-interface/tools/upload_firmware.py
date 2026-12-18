import argparse
import subprocess
from subprocess import CalledProcessError, CompletedProcess
import os
import sys
import fnmatch
from pathlib import Path

# ── configuration ─────────────────────────────────────────────────────────────
VENV_DIR   = Path(__file__).with_name(".venv")
REQUIRES   = ["mpremote>=1.26.0"]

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

REL_SRC_DIR = "../src"

def executeMpRemote(port: str, args: list[str], cwd=os.getcwd()) -> tuple[bool, CompletedProcess]:
    command = ["mpremote", "connect", port, "+"] + args
    print(">>> " + " ".join(command));
    command = [PY, "-m"] + command
    proc = subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.PIPE, universal_newlines=True, cwd=cwd)
    stdout_lines = ""
    if proc.stdout is None:
        print("Failed to capture stdout from mpremote.")
        return False, CompletedProcess(proc.args, -1)
    for line in iter(proc.stdout.readline, ''):
        stdout_lines += line
        print(line, end='')
    proc.stdout.close()
    return_code = proc.wait()
    if return_code != 0:
        print("<<<")
        print(f"executing mpremote failed with code {return_code}:")
        return False, CompletedProcess(proc.args, return_code, stdout=stdout_lines.encode())
    print("<<<")
    return True, CompletedProcess(proc.args, return_code, stdout=stdout_lines.encode())

def clearRemote(port: str) -> bool:
    """Erase the filesystem on the device at *port* using mpremote."""

    print("Getting list of files on device...")
    success, result = executeMpRemote(port, ["fs", "ls"])
    if not success:
        print("Failed to list files on device.")
        return False
    
    files = [line.split(" ")[-1] for line in result.stdout.decode().strip().splitlines()[1:]]

    if files:
        print("Clearing files on device, skipping board_id.json ...")
        if "board_id.json" in files:
            files.remove("board_id.json")
        if len(files) > 0:
            success, _ = executeMpRemote(port, ["fs", "rm", "-r"] + files)
            if not success:
                print(f"Failed to delete files.")
                return False
        else:
            print("No files to delete.")
    return True

def listUploadFiles() -> tuple[str, list[str]]:
    # get the src directory
    scriptDir = os.path.dirname(__file__)
    srcDir = os.path.abspath(os.path.join(scriptDir, REL_SRC_DIR))
    
    # load ignored files
    try:
        with open(os.path.join(srcDir, ".upload_ignore"), "r") as f:
            ignored = [line.strip() for line in f if line.strip() and not line.startswith("#")]
    except FileNotFoundError:
        print("Found no .upload_ignore file, uploading all files.")
        ignored = []
    
    file_paths = []

    for dirpath, dirnames, filenames in os.walk(srcDir):
        # Calculate relative path to root
        rel_dir = os.path.relpath(dirpath, srcDir)

        # Normalize top-level '.'
        if rel_dir == ".":
            rel_dir = ""

        # Filter out ignored directories in-place (modifies dirnames to prevent walking them)
        dirnames[:] = [
            d for d in dirnames
            if not any(fnmatch.fnmatch(os.path.join(rel_dir, d) + "/", pattern) for pattern in ignored)
        ]

        # Handle files
        for filename in filenames:
            rel_file = os.path.normpath(os.path.join(rel_dir, filename))
            # Check if this file matches any ignore pattern
            if any(fnmatch.fnmatch(rel_file, pattern) for pattern in ignored):
                continue
            file_paths.append(rel_file)

    return srcDir, file_paths

    

def uploadFirmware(port: str) -> bool:
    print("Uploading files...")
    srcDir, fileList = listUploadFiles()

    createDirs = []
    for f in fileList:
        # create any necessary directories first but only if they haven't been created yet
        dir_path = os.path.dirname(f)
        if dir_path and dir_path not in createDirs:
            createDirs.append(dir_path)
    # create any necessary directories
    command = ["fs", "mkdir"] + createDirs
    # copy all files
    for file in fileList:
        command += ["+", "fs", "cp", file, f":{file.replace(os.sep, '/')}"]

    result, _ = executeMpRemote(port, command, cwd=srcDir)
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(
        description="Upload firmware to a MicroPython-flashed RP2040"
    )
    parser.add_argument("--clear-only", help="Only clear the remote filesystem", action="store_true", default=False, required=False)
    parser.add_argument("--port", help="Serial port", default="auto", required=False)
    args = parser.parse_args()
    if not clearRemote(args.port):
        sys.exit(1)
    if args.clear_only:
        print("Clearing done.")
        sys.exit(0)
    if not uploadFirmware(args.port):
        sys.exit(1)
    print("Upload successfull.")
