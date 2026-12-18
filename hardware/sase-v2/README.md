# SASe V2 – adapted SASe

> **Draft.** Part list derived from the Fusion 360 assembly `cad/native/sase_assembly.f3z` (assembly version 11).
> Items marked **ASSUMPTION** or **TODO** need confirmation.

![SASe V2 assembly](images/sase_assembly.png)

### As built

| | |
|---|---|
| ![SASe V2 as built](images/photos/sase_built.jpg) | ![Two SASe V2 units on a stand with drain bag](images/photos/sase_built_pair_with_bag.jpg) |
| Finished sampler with the Sylphium filter holder outside the tube | Two units on a stand, with an optional drain bag to measure the filtered volume |
| ![Inner frame: 8x AA holder, OSBK boards](images/photos/sase_open_electronics.jpg) | ![Inner frame: two motors and two DRV8871 drivers](images/photos/sase_open_motors_drivers.jpg) |
| Inner frame out of the tube: 8× AA holder and OSBK boards | Other side: two 34:1 motors under the lid and the two DRV8871 driver boards |
| ![Filter holder with Sylphium eDNA Dual Filter](images/photos/sase_filter_holder.jpg) | |
| Filter holder with a Sylphium eDNA Dual Filter, lid held by magnets | |

> *SASe V2* is our further development of the original SASe V3c – not an earlier version of the original.

**Status:** first build; superseded by [Blue Robotics version](../bluerobotics/)

> **Known issue: leaks.** The 3D-printed and glued housing parts (end caps, lid) were not reliably watertight in our builds. This is why the Blue Robotics version uses an off-the-shelf enclosure. The concept could work with a revised design of the printed sealing parts.
**Based on:** SASe V3c
**Key idea:** keeps the SASe concept (3D-printed end caps and lid, two pumps on the lid, acrylic window) but with corrected dimensions, an acrylic tube (ID 80 mm, wall 5 mm) instead of the PVC pipe, a redesigned battery/electronics frame and an external filter holder. Electronics are already the OSBK modules (same as the Blue Robotics version), with two motor drivers.

**Two sampling pumps, no preservative pump.** Preservation is done by hand after retrieval with a separate Sylphium buffer syringe, so the SASe preservative pump (99:1) was not needed. Instead a second 34:1 pump was fitted to take two samples at the same time. In practice the 8× AA batteries had to be replaced after one, at most two, double samples – one reason for the larger battery pack in V2.

## Parts

![Parts overview](images/sase_parts_overview.png)

Single part images: [`images/parts/`](images/parts/)

### Custom parts

Whole assembly: [`cad/step/sase_assembly.step`](cad/step/sase_assembly.step).

| Part | STEP | STL | Qty | Size (mm) | Replaces SASe part | Notes |
|---|---|---|---|---|---|---|
| Lid | [sase_lid.step](cad/step/sase_lid.step) | [.stl](print/stl/sase_lid.stl) | 1 | 102 × 100 × 16 | Lid | corrected dimensions |
| Fixed end cap | [sase_end_cap_fixed.step](cad/step/sase_end_cap_fixed.step) | [.stl](print/stl/sase_end_cap_fixed.stl) | 1 | 102 × 99 × 25 | Fixed end cap | corrected dimensions |
| Flanged end cap | [sase_end_cap_flanged.step](cad/step/sase_end_cap_flanged.step) | [.stl](print/stl/sase_end_cap_flanged.stl) | 1 | 102 × 100 × 20 | Flanged end cap | corrected dimensions |
| Motor sleeve left | [sase_motor_sleeve_left.step](cad/step/sase_motor_sleeve_left.step) | [.stl](print/stl/sase_motor_sleeve_left.stl) | 1 | 35 × 31 × 16 | Motor sleeve left | |
| Motor sleeve right | [sase_motor_sleeve_right.step](cad/step/sase_motor_sleeve_right.step) | [.stl](print/stl/sase_motor_sleeve_right.stl) | 1 | 35 × 31 × 16 | Motor sleeve right | |
| Chassis | [sase_chassis.step](cad/step/sase_chassis.step) | [.stl](print/stl/sase_chassis.stl) | 1 | 31 × 72 × 138 | Battery + circuit housing | inner frame: holds the 8× AA holder, electronics and filter holder |
| Battery cover | [sase_cover_battery.step](cad/step/sase_cover_battery.step) | [.stl](print/stl/sase_cover_battery.stl) | 1 | 7 × 39 × 81 | Battery cover | |
| Filter holder base | [sase_filter_holder_base.step](cad/step/sase_filter_holder_base.step) | [.stl](print/stl/sase_filter_holder_base.stl) | 1 | 70 × 185 × 17 | Sample cartridge | for a Sylphium filter |
| Filter holder lid | [sase_filter_holder_lid.step](cad/step/sase_filter_holder_lid.step) | [.stl](print/stl/sase_filter_holder_lid.stl) | 1 | 70 × 116 × 5 | Sample cartridge cover | |
| Acrylic window | [sase_acrylic_window.step](cad/step/sase_acrylic_window.step) | – | 1 | Ø 90 × 5 | Acrylic window | laser cut; see SASe [`acrylicWindow.dxf`](../../upstream/sase-v3c/laser/dxf/acrylicWindow.dxf) |

Print settings: lid and both end caps in **nylon, powder-bed fusion (SLS/MJF), printed fully solid (no infill)** so they are as watertight as possible. The parts inside the tube or outside the pressure housing (motor sleeves, chassis, battery cover, filter holder) are **FDM-printed in PLA or ASA** (ours were PLA). See [`bom.csv`](bom.csv).

### Purchased parts

| Part | ASSUMPTION: what it is | Qty |
|---|---|---|
| `acrylic_tube` | acrylic tube, ID 80 mm, wall 5 mm (OD 90 mm), replaces 3" PVC pipe; does not need to be clear | 1 |
| `100_series_pump_head_only` | Williamson 100-series pump head | 2 |
| `25d-metal-gearmotor-34-47` | Pololu 25D gearmotor 34:1 without encoder (both motors 34:1) | 2 |
| `Blu-Sub_M10_Rotary_On-Off_Switch_Alum` | M10 rotary on/off switch (new vs. SASe) | 1 |
| `X_ring_compressed` | shaft X-ring | 2 |
| – | 8× AA battery holder (as SASe) | 1 |

Download links to the vendor models of pump head, motor and switch: [`cad/vendor_parts/`](cad/vendor_parts/).

Screws, nuts, magnets, tubing, connectors and the optional drain bag are listed in [`bom.csv`](bom.csv).

Full part list: [`bom.csv`](bom.csv). Shops and suppliers named there are only examples: buy standard parts (screws, O-/X-rings, tubing, connectors, batteries) locally or from a national supplier.

## Electronics

Same as [Blue Robotics version](../bluerobotics/README.md#electronics): OSBK **m2** + **i2** (v2.0, AWI), but with **two** Hailege DRV8871 motor driver boards (one per pump). Replaces the SASe board / Teensy 3.5.

## Open questions

See [TODO.md](../../TODO.md). SASe V2-specific:

## Build notes

Only steps that differ from the original [build instructions](../../upstream/sase-v3c/docs/BuildInstructions.pdf):

1. TODO

## Tested

- No depth tests: the last prototype leaked.
- Deployments so far: sampling from a bucket.

Datasheets and wiring: [docs/datasheets.md](../../docs/datasheets.md).
