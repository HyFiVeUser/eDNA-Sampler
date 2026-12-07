# SASe V3c vs. Version 1 vs. Version 2

> **Draft.** The "SASe V3c" column is filled from the original files and paper. V1/V2 columns: **TODO**.
> Mark a cell "= SASe" or "= V1" when unchanged, so the differences stand out.

## At a glance

| Feature | SASe V3c (original) | Version 1 | Version 2 |
|---|---|---|---|
| Purpose / use case | Autonomous subsurface eDNA sampling, programmable volume and timing | TODO | TODO |
| Housing | 3" ID Schedule 40 PVC pipe (4.25" long), 3D-printed end caps, acrylic window, O-ring sealed lid | SASe end caps and lid redrawn with corrected dimensions, clear acrylic tube (ASSUMPTION) | Blue Robotics 3" watertight enclosure (acrylic tube 240 mm, O-ring flanges, blank end cap) + custom pump end cap |
| Max. depth (tested) | <see paper> | TODO | TODO |
| Printing process / material | SLA (Formlabs Form 2), standard black resin, 0.1 mm layers | Nylon, powder bed (SLS/MJF), fully solid | Nylon, powder bed, fully solid; pump end cap machined aluminium |
| Filter | Sterivex 0.22 µm, luer lock (SVGVL10RC) with check valves | external Sylphium filter holder (ASSUMPTION) | TODO – filter mount not designed yet |
| Sample pump | Williamson 100-series peristaltic pump, 34:1 Pololu gearmotor with encoder | **2×** Williamson + Pololu 34:1 (two parallel samples) | Williamson 100-series pump head outside on end cap, Pololu 25D 34:1 gearmotor |
| Preservative delivery | 10 mL syringe + second peristaltic pump, 99:1 Pololu gearmotor | **removed** – manual preservation after retrieval | **removed** – preserved manually after retrieval (purity concerns) |
| Preservative | DNAGard (discontinued); alternative Zymo DNA/RNA Shield | TODO | manual, product TODO |
| Max. sample volume | 2000 mL (firmware limit V3c) | TODO | TODO |
| Number of samples per deployment | 1 cartridge | 2 (in parallel); batteries last 1–2 double samples | 1 |
| Microcontroller | Teensy 3.5 | OSBK m2 mainboard v2.0 (AWI) | OSBK m2 mainboard v2.0 (AWI) |
| User interface | 0.96" OLED + IR remote; reed switch (magnet) | + M10 rotary on/off switch | TODO |
| Data logging | microSD card (SdFat) | TODO | TODO |
| Power | 8× AA NiMH (12 V + 6 V tap) | 8× AA holder in `Battery_Housing_redesigned` | 12-cell pack, TODO chemistry/voltage |
| PCB | Custom 2-layer, 64.2 × 64.2 mm (SASeBoard15) | OSBK m2 + i2 v2.0; 2× Hailege DRV8871 motor driver | OSBK m2 + i2 v2.0; Hailege DRV8871 motor driver board |
| Firmware | SASeV3c (Arduino/Teensyduino) | TODO | TODO |
| Approx. material cost | see `upstream/sase-v3c/docs/bom.csv` (USD, 2021) | TODO | TODO |
| CAD files | STL/DXF/Gerber only (no source) | Fusion 360 + STEP + STL | Fusion 360 + STEP + STL |

## Part-by-part

| Part (SASe name) | SASe file | V1 | V2 | Why changed |
|---|---|---|---|---|
| Fixed end cap | `saseFixedEndCap.stl` | `fixed_endcap_cor_dim` | Blue Robotics blank end cap (purchased) | off-the-shelf enclosure |
| Flanged end cap | `saseFlangedEndcap.stl` | `flanged_Endcap_cor_dim` | Blue Robotics O-ring flange (purchased) | off-the-shelf enclosure |
| Lid | `saseLid.stl` | `Sase_Lid_cor_dim` | `EndCap_Pump` | pump head mounted outside |
| Motor sleeve left / right | `motorSleeveLeft/Right.stl` | `motorSleeve_left_new` / `_right_new` | `Motor_sleeve_BR` (one sleeve) | only one motor |
| Sample cartridge + cover | `sampleCartridge.stl`, `sampleCartridgeCover.stl` | `Sylphium_fliter_bottom_part` + `NewLid` | TODO – filter mount open | |
| Circuit housing + face plate | `saseCircuitHousing.stl`, `saseCHFacePlate.stl` | TODO | `Tray_rect_individual_OSBK` on `RAILS_individual_115` | OSBK electronics |
| Battery housing + cover | `saseBattHousing.stl`, `saseBattCover.stl` | `Battery_Housing_redesigned` + `new_battery_lid` | `Batteriehalturung` + `Tray_individual_3_Corner` | |
| Acrylic window / test cap | `acrylicWindow.dxf`, `acrylicTestCap.dxf` | `acrylic_window` | not needed (acrylic tube) | |
| Circuit board | `SASeBoard15` Gerber | OSBK m2 + i2 v2.0, 2× DRV8871 driver | OSBK m2 + i2 v2.0, DRV8871 driver | |
| Firmware | `SASeV3c.ino` | TODO | TODO | |
| *New parts* | – | TODO | TODO | |

## Field / lab results

| Test | SASe (paper) | V1 | V2 |
|---|---|---|---|
| TODO e.g. leak test depth | | | |
| TODO e.g. volume accuracy | | | |
