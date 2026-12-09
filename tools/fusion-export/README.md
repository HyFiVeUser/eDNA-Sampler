# Fusion export script

`ExportForRepo` exports an open Fusion assembly into the layout of one hardware version:
STEP of the whole assembly, STEP + STL of every custom part, and `parts_export.csv`
(name, quantity in the assembly, material, mass, file paths) as a starting point for `bom.csv`.

## Setup (once)
1. Copy the folder `ExportForRepo` (both files) somewhere on your computer.
2. In Fusion: **Utilities › Add-Ins › Scripts and Add-Ins** (Shift+S).
3. Click **+** and choose the `ExportForRepo` folder ("Script or add-in from device").

## Use
1. Open the assembly (e.g. `br_assembly`).
2. Shift+S › select `ExportForRepo` › **Run**.
3. Choose the target folder, e.g. `hardware/bluerobotics` of the repository.

Purchased parts (Blue Robotics, Pololu, pump head, switch, …) are not exported but listed in the CSV.
Adjust `SKIP_PREFIXES` and `RENAME` at the top of the script if needed.
