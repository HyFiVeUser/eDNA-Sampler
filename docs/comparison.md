# SASe V3c vs. SASe V2 vs. Blue Robotics

> **Draft.** The "SASe V3c" column is filled from the original files and paper. SASe V2/Blue Robotics columns: **TODO**.
> Mark a cell "= SASe" or "= SASe V2" when unchanged, so the differences stand out.

## At a glance

| Feature | SASe V3c (original) | SASe V2 | Blue Robotics |
|---|---|---|---|
| Purpose / use case | Autonomous subsurface eDNA sampling, programmable volume and timing | TODO | TODO |
| Housing | 3" ID Schedule 40 PVC pipe (4.25" long), 3D-printed end caps, acrylic window, O-ring sealed lid | SASe end caps and lid redrawn with corrected dimensions, clear acrylic tube (ASSUMPTION) | Blue Robotics 3" watertight enclosure (acrylic tube 240 mm, O-ring flanges, blank end cap) + custom pump end cap |
| Max. depth (tested) | see paper | not tested (prototype leaked) | not tested yet (not fully assembled) |
| Printing process / material | SLA (Formlabs Form 2), standard black resin, 0.1 mm layers | Nylon, powder bed (SLS/MJF), fully solid | FDM, PLA (ASA possible), inside the enclosure; pump end cap machined aluminium |
| Filter | Sterivex 0.22 µm, luer lock (SVGVL10RC) with check valves | external Sylphium filter holder (ASSUMPTION) | TODO – filter mount not designed yet |
| Sample pump | Williamson 100-series peristaltic pump, 34:1 Pololu gearmotor with encoder | **2×** Williamson + Pololu 34:1 (two parallel samples) | Williamson 100-series pump head outside on end cap, Pololu 25D 34:1 gearmotor |
| Preservative delivery | 10 mL syringe + second peristaltic pump, 99:1 Pololu gearmotor | **removed** – manual preservation after retrieval | **removed** – preserved manually after retrieval (purity concerns) |
| Preservative | DNAGard (discontinued); alternative Zymo DNA/RNA Shield | manual, separate Sylphium buffer syringe | manual, separate Sylphium buffer syringe |
| Max. sample volume | 2000 mL (firmware limit V3c) | TODO | TODO |
| Number of samples per deployment | 1 cartridge | 2 (in parallel); batteries last 1–2 double samples | 1 |
| Microcontroller | Teensy 3.5 | OSBK m2 mainboard v2.0 (AWI) | OSBK m2 mainboard v2.0 (AWI) |
| User interface | 0.96" OLED + IR remote; reed switch (magnet) | + M10 rotary on/off switch | TODO |
| Data logging | microSD card (SdFat) | TODO | TODO |
| Power | 8× AA NiMH (12 V + 6 V tap) | 8× AA holder in `sase_chassis` | Li-ion 4S3P, 12× Samsung INR18650-35E (14.4 V, approx. 10 Ah) |
| PCB | Custom 2-layer, 64.2 × 64.2 mm (SASeBoard15) | OSBK m2 + i2 v2.0; 2× Hailege DRV8871 motor driver | OSBK m2 + i2 v2.0; Hailege DRV8871 motor driver board |
| Firmware | SASeV3c (Arduino/Teensyduino); upstream SASeV4 (2024) ports it to Teensy 4.1, see `upstream/sase-v3c/README.md` | TODO | TODO |
| Approx. material cost | see `upstream/sase-v3c/docs/bom.csv` (USD, 2021) | TODO | TODO |
| CAD files | STL/DXF/Gerber + STEP (no native source) | Fusion 360 + STEP + STL | Fusion 360 + STEP + STL |

## Part-by-part

| Part (SASe name) | SASe file (STL / STEP) | SASe V2 | Blue Robotics | Why changed |
|---|---|---|---|---|
| Fixed end cap | `saseFixedEndCap.stl` / `SASe_fixedCap.step` | `sase_end_cap_fixed` | Blue Robotics blank end cap (purchased) | off-the-shelf enclosure |
| Flanged end cap | `saseFlangedEndcap.stl` / `SASe_3inch_endcap.step` | `sase_end_cap_flanged` | Blue Robotics O-ring flange (purchased) | off-the-shelf enclosure |
| Lid | `saseLid.stl` / `SASe_motorMount.step` | `sase_lid` | `br_end_cap_pump` | pump head mounted outside |
| Motor sleeve left / right | `motorSleeveLeft/Right.stl` / `SASe_motorSleeve1/2.step` | `sase_motor_sleeve_left` / `_right_new` | `br_motor_sleeve` (one sleeve) | only one motor |
| Sample cartridge + cover | `sampleCartridge.stl`, `sampleCartridgeCover.stl` / `SASe_bottomCover.step`, `SASe_topCover.step` | `sase_filter_holder_base` + `sase_filter_holder_lid` | TODO – filter mount open | |
| Circuit housing + face plate | `saseCircuitHousing.stl`, `saseCHFacePlate.stl` / `SASe_circuitHousing.step`, `SASe_facePlate.step` | TODO | `br_tray_electronics` on `br_rail_115mm` | OSBK electronics |
| Battery housing + cover | `saseBattHousing.stl`, `saseBattCover.stl` / `SASe_battHolder.step`, `SASe_battCover.step` | `sase_chassis` + `sase_cover_battery` | `br_retainer_battery` + `br_tray_battery` | |
| Acrylic window / test cap | `acrylicWindow.dxf`, `acrylicTestCap.dxf` | `sase_acrylic_window` | not needed (acrylic tube) | |
| Circuit board | `SASeBoard15` Gerber | OSBK m2 + i2 v2.0, 2× DRV8871 driver | OSBK m2 + i2 v2.0, DRV8871 driver | |
| Firmware | `SASeV3c.ino` (upstream V4: `SASeV4.ino`, not copied) | TODO | TODO | |
| *New parts* | – | TODO | TODO | |

## Field / lab results

| Test | SASe (paper) | SASe V2 | Blue Robotics |
|---|---|---|---|
| Depth / leak test | see paper | not done (prototype leaked) | not done yet |
| Deployments | see paper | sampling from a bucket | – |
