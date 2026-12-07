# Version 1 – adapted SASe

> **Draft.** Part list derived from the Fusion 360 assembly `cad/native/Assembly_SASe_V1.f3z` (assembly version 11).
> Items marked **ASSUMPTION** or **TODO** need confirmation.

![V1 assembly](images/assembly.png)

**Status:** first build; superseded by [Version 2](../v2/)

> **Known issue: leaks.** The 3D-printed and glued housing parts (end caps, lid) were not reliably watertight in our builds. This is why Version 2 uses a Blue Robotics enclosure. The concept could work with a revised design of the printed sealing parts.
**Based on:** SASe V3c
**Key idea:** keeps the SASe concept (3D-printed end caps and lid, two pumps on the lid, acrylic window) but with corrected dimensions, a clear acrylic tube instead of the PVC pipe (ASSUMPTION), a redesigned battery/electronics frame and an external filter holder. Electronics are already the OSBK modules (same as V2), with two motor drivers.

**Two sampling pumps, no preservative pump.** Preservation is done by hand after retrieval, so the SASe preservative pump (99:1) was not needed. Instead a second 34:1 pump was fitted to take two samples at the same time. In practice the 8× AA batteries had to be replaced after one, at most two, double samples – one reason for the larger battery pack in V2.

## Parts

### Custom parts

Whole assembly: [`cad/step/Assembly_V1.step`](cad/step/Assembly_V1.step).

| Part | STEP | STL | Qty | Size (mm) | Replaces SASe part | Notes |
|---|---|---|---|---|---|---|
| Lid | [Sase_Lid_cor_dim.step](cad/step/Sase_Lid_cor_dim.step) | [.stl](print/stl/Sase_Lid_cor_dim.stl) | 1 | 102 × 100 × 16 | Lid | corrected dimensions |
| Fixed end cap | [fixed_endcap_cor_dim.step](cad/step/fixed_endcap_cor_dim.step) | [.stl](print/stl/fixed_endcap_cor_dim.stl) | 1 | 102 × 99 × 25 | Fixed end cap | corrected dimensions |
| Flanged end cap | [flanged_endcap.step](cad/step/flanged_endcap.step) | [.stl](print/stl/flanged_endcap.stl) | 1 | 102 × 100 × 20 | Flanged end cap | corrected dimensions |
| Motor sleeve left | [motorSleeve_left_new.step](cad/step/motorSleeve_left_new.step) | [.stl](print/stl/motorSleeve_left_new.stl) | 1 | 35 × 31 × 16 | Motor sleeve left | |
| Motor sleeve right | [motorSleeve_right_new.step](cad/step/motorSleeve_right_new.step) | [.stl](print/stl/motorSleeve_right_new.stl) | 1 | 35 × 31 × 16 | Motor sleeve right | |
| Battery housing | [Battery_Housing_redesigned.step](cad/step/Battery_Housing_redesigned.step) | [.stl](print/stl/Battery_Housing_redesigned.stl) | 1 | 31 × 72 × 138 | Battery + circuit housing | holds the 8× AA holder and the electronics |
| Battery lid | [new_battery_lid.step](cad/step/new_battery_lid.step) | [.stl](print/stl/new_battery_lid.stl) | 1 | 7 × 39 × 81 | Battery cover | |
| Filter holder base | [Sylphium_fliter_bottom_part.step](cad/step/Sylphium_fliter_bottom_part.step) | [.stl](print/stl/Sylphium_fliter_bottom_part.stl) | 1 | 70 × 185 × 17 | Sample cartridge | for a Sylphium filter |
| Filter holder lid | [NewLid.step](cad/step/NewLid.step) | [.stl](print/stl/NewLid.stl) | 1 | 70 × 116 × 5 | Sample cartridge cover | |
| Acrylic window | [acrylic_window.step](cad/step/acrylic_window.step) | – | 1 | Ø 90 × 5 | Acrylic window | laser cut; see SASe [`acrylicWindow.dxf`](../../upstream/sase-v3c/laser/dxf/acrylicWindow.dxf) |

Print settings (both versions): **nylon, powder-bed fusion (SLS/MJF), printed fully solid (no infill)** so the parts are watertight.

### Purchased parts

| Part | ASSUMPTION: what it is | Qty |
|---|---|---|
| `acrylic_tube` | clear acrylic tube, replaces 3" PVC pipe – size TODO | 1 |
| `100_series_pump_head_only` | Williamson 100-series pump head | 2 |
| `25d-metal-gearmotor-34-47` | Pololu 25D gearmotor 34:1 with encoder (both motors 34:1) | 2 |
| `Blu-Sub_M10_Rotary_On-Off_Switch_Alum` | M10 rotary on/off switch (new vs. SASe) | 1 |
| `X_ring_compressed` | shaft X-ring | 2 |
| – | 8× AA battery holder (as SASe) | 1 |

Full part list: [`bom.csv`](bom.csv).

## Electronics

Same as [Version 2](../v2/README.md#electronics): OSBK **m2** + **i2** (v2.0, AWI), but with **two** Hailege DRV8871 motor driver boards (one per pump). Replaces the SASe board / Teensy 3.5.

## Open questions

See [TODO.md](../../TODO.md). V1-specific:

## Build notes

Only steps that differ from the original [build instructions](../../upstream/sase-v3c/docs/BuildInstructions.pdf):

1. TODO

## Tested

<where, how deep, how long, what worked, what did not>
