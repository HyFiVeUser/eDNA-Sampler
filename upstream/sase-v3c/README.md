# SASe V3c – original files (unmodified)

Copied unchanged from Mendeley Data, doi:[10.17632/y3dgh36zt9.2](https://doi.org/10.17632/y3dgh36zt9.2)
(Nathan Formel, Version 2, 2021-09-10), license **CC BY 4.0**.
Paper: Formel et al., *HardwareX* 2021, doi:[10.1016/j.ohx.2021.e00239](https://doi.org/10.1016/j.ohx.2021.e00239).

Only the inner zip files were unpacked and macOS metadata removed. `docs/bom.csv` is a conversion of `BillofMaterials.docx`.

| Folder | Content |
|---|---|
| `firmware/` | `SASeV3c.ino` (Teensy 3.5, Arduino/Teensyduino) |
| `cad/stl/` | 11 SLA-printed parts (end caps, lid, motor sleeves, sample cartridge, circuit and battery housing) |
| `cad/step/` | the same 11 parts as STEP (from `SASe_STEP_Files.zip`, added to the dataset in Version 3, 2022-07-25) |
| `laser/dxf/` | acrylic window, acrylic test cap |
| `electronics/` | SASeBoard15 Gerber + drill files (2-layer, 64.2 × 64.2 mm) |
| `docs/` | Bill of materials, build instructions, operation instructions |

Note: no native CAD source files were published for SASe. Since dataset Version 3 the parts are also available as
neutral STEP files; those were taken from Mendeley Data Version 4, doi:[10.17632/y3dgh36zt9.4](https://doi.org/10.17632/y3dgh36zt9.4)
(2024-05-31, CC BY 4.0), unchanged (SHA-256 of the zip: `286378457099c633b2d5eae543f69eeb0c44795556adf84a9479063866f66787`).

## STEP files: names and matching STL

The STEP files use other part names than the STLs. They were matched by their main dimensions (thickness, width,
length, largest diameter), which agree with the STLs; no geometry differences were found, so they appear to be the V3c parts.
This was a size check, not a full shape comparison. STEP units are metres.

| STEP file | Same part as STL | Part |
|---|---|---|
| `SASe_3inch_endcap.step` | `saseFlangedEndcap.stl` | flanged end cap |
| `SASe_fixedCap.step` | `saseFixedEndCap.stl` | fixed end cap |
| `SASe_motorMount.step` | `saseLid.stl` | lid (carries the pump motors) |
| `SASe_motorSleeve1.step` / `SASe_motorSleeve2.step` | `motorSleeveLeft.stl` / `motorSleeveRight.stl` | motor sleeves (the two are near-identical; left/right assignment not checked) |
| `SASe_bottomCover.step` / `SASe_topCover.step` | `sampleCartridge.stl` / `sampleCartridgeCover.stl` | sample cartridge and its cover |
| `SASe_circuitHousing.step` | `saseCircuitHousing.stl` | circuit housing |
| `SASe_facePlate.step` | `saseCHFacePlate.stl` | circuit housing face plate |
| `SASe_battHolder.step` | `saseBattHousing.stl` | battery housing |
| `SASe_battCover.step` | `saseBattCover.stl` | battery cover |

## Newer upstream versions (not copied)

The Mendeley dataset is now at **Version 4** (2024-05-31). Compared with the Version 2 copy in this folder, only two files were added;
all other files (STL, DXF, Gerber, BOM, build and operation instructions) are unchanged:

- `SASe_STEP_Files.zip` (Version 3, 2022) – included above as `cad/step/`.
- `SASeV4.zip` (firmware `SASeV4.ino`, 2024) – **not included**, because our versions use OSBK electronics and do not run the SASe firmware.
  It is a port of SASeV3c to the **Teensy 4.1** with the same menu, pins and sampling logic. Main changes: updated IRremote, SdFat/SD and ADC
  library APIs and new IR remote codes; `Snooze.sleep` instead of `hibernate` (hibernate no longer works on Teensy 4, so standby current is
  higher; two Snooze library files must be patched); encoder volumes taken as `abs()` to fix motors that never stopped; preservative
  volume 8 → 7 mL; voltage divider factor 3.93 → 4.9. The build and operation instructions were not updated and still describe the Teensy 3.5.
