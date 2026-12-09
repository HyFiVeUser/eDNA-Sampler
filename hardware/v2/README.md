# Version 2 – "Blue Robotics version"

> **Draft.** Part list derived from the Fusion 360 assembly `cad/native/Assembly_V2.f3z` (assembly version 16).
> Items marked **ASSUMPTION** or **TODO** need confirmation.

![V2 assembly](images/assembly.png)

**Status:** <prototype / field-tested / recommended>
**Based on:** SASe V3c (and Version 1?)
**Key idea:** replaces the SASe PVC/epoxy housing with an off-the-shelf Blue Robotics watertight enclosure (3" series, acrylic tube, O-ring flanges). One pump head sits outside on a custom end cap; motor, electronics and battery are inside on a rail-and-tray frame. Electronics are based on the open-source **OSBK** modules from AWI instead of the SASe Teensy board. Preservation is done **manually after retrieval**, not in the device (see below).

## Parts

### Custom parts (designed in this project)

Whole assembly: [`cad/step/Assembly_V2.step`](cad/step/Assembly_V2.step) (includes the vendor models for reference).

| Part | STEP | STL | Qty | Size (mm) | Replaces SASe part | Notes |
|---|---|---|---|---|---|---|
| Pump end cap | [EndCap_Pump.step](cad/step/EndCap_Pump.step) | [EndCap_Pump.stl](print/stl/EndCap_Pump.stl) | 1 | 95 × 89 × 6 | Lid | carries pump head, motor and switch. **Aluminium, machined from a Blue Robotics blank end cap `WTE3-M-END-CAP-R1`** (bought as stock). Machining drawing: [drawings/EndCap_Pump_drawing_rev2.pdf](drawings/EndCap_Pump_drawing_rev2.pdf) |
| Motor sleeve | [Motor_sleeve_BR.step](cad/step/Motor_sleeve_BR.step) | [Motor_sleeve_BR.stl](print/stl/Motor_sleeve_BR.stl) | 1 | 35 × 34 × 15 | Motor sleeve left/right | |
| Rail | [RAILS_individual_115.step](cad/step/RAILS_individual_115.step) | [RAILS_individual_115.stl](print/stl/RAILS_individual_115.stl) | 2 | 15 × 6 × 116 | – (new) | 115 mm |
| Round tray | [Tray_individual_3_Corner.step](cad/step/Tray_individual_3_Corner.step) | [Tray_individual_3_Corner.stl](print/stl/Tray_individual_3_Corner.stl) | 2 | 69 × 74 × 6 | – (new) | |
| Electronics tray | [Tray_rect_individual_OSBK.step](cad/step/Tray_rect_individual_OSBK.step) | [Tray_rect_individual_OSBK.stl](print/stl/Tray_rect_individual_OSBK.stl) | 1 | 68 × 12 × 62 | Circuit housing + face plate | carries the OSBK boards |
| Battery holder bar | [Batteriehalturung.step](cad/step/Batteriehalturung.step) | [Batteriehalturung.stl](print/stl/Batteriehalturung.stl) | 3 | 7 × 82 × 3.5 | Battery housing + cover | |

Print settings (both versions): **nylon, powder-bed fusion (SLS/MJF), printed fully solid (no infill)** so the parts are watertight.

### Purchased parts (vendor models in the assembly)

| Part in assembly | ASSUMPTION: what it is | Vendor | Qty |
|---|---|---|---|
| `BR-102649-240_RevA` | Acrylic tube, 3" series, 240 mm | Blue Robotics | 1 |
| `BR-100416_RevC` | O-ring flange, 3" series | Blue Robotics | 2? |
| `WTE3-M-END-CAP-R1` | Blank end cap, 3" series | Blue Robotics | 2 (one closes the tube, one is machined into `EndCap_Pump`) |
| `Blu-Sub_M10_Rotary_On-Off_Switch_Alum` | M10 rotary on/off switch | TODO (Blue Robotics?) | 1 |
| `25d-metal-gearmotor-34-47` | 25D metal gearmotor 34:1 with encoder | Pololu | 1 |
| `100_series_pump_head_only` | 100-series peristaltic pump head | Williamson | 1 |
| `battery_pack` (`battery_pack_12x`) | 12-cell battery pack – cell type? | TODO | 1 |
| `X_ring_compressed` | shaft X-ring | – | 1 |

> Vendor models are not exported as separate files; they only appear inside the assembly STEP. Full part list: [`bom.csv`](bom.csv).

## Electronics

| Function | Part | Version | Source / license |
|---|---|---|---|
| Mainboard | OSBK **m2** | v2.0 | [gitlab.awi.de/osbk](https://gitlab.awi.de/osbk) – AWI / Helmholtz Innovation Platform SOOP, CERN-OHL-P-2.0 |
| Interface module | OSBK **i2** | v2.0 | same |
| Motor driver | Hailege breakout board with TI **DRV8871** H-bridge | – | purchased |

Replaces in SASe: Teensy 3.5, custom SASeBoard15 PCB, IRLB8721 MOSFETs. TODO: are OLED display, IR remote and reed switch still used? Is the firmware new (link / folder)?

## Design decisions

- **Single pump, manual preservation.** SASe pumps preservative (DNAGard) into the filter with a second pump. V2 has only one pump head; the filter is preserved by hand after retrieval, because of concerns about contamination/purity when the preservative system is integrated.
- **One pump instead of two.** V1 had two 34:1 pumps for parallel double samples, but the 8× AA batteries lasted only 1–2 double samples. V2 goes back to one pump with a larger 12-cell battery pack.
- **Off-the-shelf enclosure** (Blue Robotics) instead of a glued PVC/SLA housing. TODO: one sentence on why (depth rating, reusability, no epoxy?).

## Open questions

See [TODO.md](../../TODO.md). V2-specific:
- Filter mount (Sterivex holder, tubing, check valves) is not designed yet.
- Battery chemistry and voltage of the 12-cell pack.
- Depth rating tested?

## Build notes

Only steps that differ from the original [build instructions](../../upstream/sase-v3c/docs/BuildInstructions.pdf):

1. TODO

## Tested

<where, how deep, how long, what worked, what did not>
