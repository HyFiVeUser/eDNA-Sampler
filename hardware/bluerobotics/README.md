# Blue Robotics version

> **Draft.** Part list derived from the Fusion 360 assembly `cad/native/br_assembly.f3z` (assembly version 16).
> Items marked **ASSUMPTION** or **TODO** need confirmation.

![Blue Robotics assembly](images/br_assembly.png)

### As built

<img src="images/photos/br_built.jpg" alt="Blue Robotics version as built" width="400">

**Status:** prototype
**Based on:** SASe V3c (and SASe V2?)
**Key idea:** replaces the SASe PVC/epoxy housing with an off-the-shelf Blue Robotics watertight enclosure (3" series, acrylic tube, O-ring flanges). One pump head sits outside on a custom end cap; motor, electronics and battery are inside on a rail-and-tray frame. Electronics are based on the open-source **OSBK** modules from AWI instead of the SASe Teensy board. Preservation is done **manually after retrieval**, not in the device (see below).

## Parts

![Parts overview](images/br_parts_overview.png)

Single part images: [`images/parts/`](images/parts/)

### Custom parts (designed in this project)

Whole assembly: [`cad/step/br_assembly.step`](cad/step/br_assembly.step) (includes the vendor models for reference).

| Part | STEP | STL | Qty | Size (mm) | Replaces SASe part | Notes |
|---|---|---|---|---|---|---|
| Pump end cap | [br_end_cap_pump.step](cad/step/br_end_cap_pump.step) | [br_end_cap_pump.stl](print/stl/br_end_cap_pump.stl) | 1 | 95 × 89 × 6 | Lid | carries pump head, motor and switch. **Aluminium, machined from a Blue Robotics blank end cap `WTE3-M-END-CAP-R1`** (bought as stock). Machining drawing: [drawings/br_end_cap_pump_drawing_rev2.pdf](drawings/br_end_cap_pump_drawing_rev2.pdf) |
| Motor sleeve | [br_motor_sleeve.step](cad/step/br_motor_sleeve.step) | [br_motor_sleeve.stl](print/stl/br_motor_sleeve.stl) | 1 | 35 × 34 × 15 | Motor sleeve left/right | |
| Rail | [br_rail_115mm.step](cad/step/br_rail_115mm.step) | [br_rail_115mm.stl](print/stl/br_rail_115mm.stl) | 2 | 15 × 6 × 116 | – (new) | 115 mm |
| Round tray | [br_tray_battery.step](cad/step/br_tray_battery.step) | [br_tray_battery.stl](print/stl/br_tray_battery.stl) | 2 | 69 × 74 × 6 | – (new) | |
| Electronics tray | [br_tray_electronics.step](cad/step/br_tray_electronics.step) | [br_tray_electronics.stl](print/stl/br_tray_electronics.stl) | 1 | 68 × 12 × 62 | Circuit housing + face plate | carries the OSBK boards |
| Battery retainer | [br_retainer_battery.step](cad/step/br_retainer_battery.step) | [br_retainer_battery.stl](print/stl/br_retainer_battery.stl) | 3 | 7 × 82 × 3.5 | Battery housing + cover | |

Print settings: **FDM in PLA (ASA also possible)**. All printed parts sit inside the Blue Robotics enclosure, so they do not need to be watertight. The pump end cap is not printed but machined from aluminium (see above).

Screws: mainly 5× M3 × 8 mm socket head cap screws and 16× sheet metal screws 2.9 × 10.5 mm. Screws and O-rings supplied with the pump head or the Blue Robotics parts are not listed in [`bom.csv`](bom.csv).

### Purchased parts (vendor models in the assembly)

| Part in assembly | ASSUMPTION: what it is | Vendor | Qty |
|---|---|---|---|
| `BR-102649-240_RevA` | Acrylic tube, 3" series, 240 mm | Blue Robotics | 1 |
| `BR-100416_RevC` | O-ring flange, 3" series | Blue Robotics | 2? |
| `WTE3-M-END-CAP-R1` | Blank end cap, 3" series | Blue Robotics | 2 (one closes the tube, one is machined into `br_end_cap_pump`) |
| `Blu-Sub_M10_Rotary_On-Off_Switch_Alum` | M10 rotary on/off switch | TODO (Blue Robotics?) | 1 |
| `25d-metal-gearmotor-34-47` | 25D metal gearmotor 34:1 without encoder (firmware does not read an encoder) | Pololu | 1 |
| `100_series_pump_head_only` | 100-series peristaltic pump head | Williamson | 1 |
| `battery_pack` (`battery_pack_12x`) | Li-ion pack 4S3P, 12× Samsung INR18650-35E, 14.4 V nominal, approx. 10 Ah – see [electronics/battery.md](electronics/battery.md) | cells: NKON; pack assembled by a specialist company | 1 |
| `X_ring_compressed` | shaft X-ring | – | 1 |

> Download links to the vendor models of pump head, motor and switch: [`cad/vendor_parts/`](cad/vendor_parts/). **Fallback:** the original Blue Robotics models of tube, flange, blank end cap and clamp are in [`cad/bluerobotics_original/`](cad/bluerobotics_original/), in case these parts should not be bought from Blue Robotics. Full part list: [`bom.csv`](bom.csv). Shops and suppliers named there are only examples: buy standard parts (screws, O-/X-rings, tubing, connectors, batteries) locally or from a national supplier.

## Electronics

| Function | Part | Version | Source / license |
|---|---|---|---|
| Mainboard | OSBK **m2** | v2.0 | [gitlab.awi.de/osbk](https://gitlab.awi.de/osbk) – AWI / Helmholtz Innovation Platform SOOP, CERN-OHL-P-2.0 |
| Interface module | OSBK **i2** | v2.0 | same |
| Motor driver | Hailege breakout board with TI **DRV8871** H-bridge | – | purchased |
| Battery | Li-ion pack 4S3P (12× Samsung INR18650-35E), 14.4 V nominal | – | [electronics/battery.md](electronics/battery.md) |

Replaces in SASe: Teensy 3.5, custom SASeBoard15 PCB, IRLB8721 MOSFETs. TODO: are OLED display, IR remote and reed switch still used? Is the firmware new (link / folder)?

## Design decisions

- **Single pump, manual preservation.** SASe pumps preservative (DNAGard) into the filter with a second pump. The Blue Robotics version has only one pump head; the filter is preserved by hand after retrieval with a separate Sylphium buffer syringe (as in SASe V2), because of concerns about contamination/purity when the preservative system is integrated.
- **One pump instead of two.** SASe V2 had two 34:1 pumps for parallel double samples, but the 8× AA batteries lasted only 1–2 double samples. The Blue Robotics version goes back to one pump with a larger 12-cell Li-ion pack (4S3P, Samsung INR18650-35E, see [electronics/battery.md](electronics/battery.md)).
- **Off-the-shelf enclosure** (Blue Robotics) instead of a glued PVC/SLA housing. TODO: one sentence on why (depth rating, reusability, no epoxy?).

## Open questions

See [TODO.md](../../TODO.md). Blue Robotics-specific:
- Filter mount (Sterivex holder, tubing, check valves) is not designed yet.
- Battery pack: runtime per charge, wire gauge (charger: see [electronics/battery.md](electronics/battery.md)).
- Depth rating not tested yet.

## Build notes

Only steps that differ from the original [build instructions](../../upstream/sase-v3c/docs/BuildInstructions.pdf):

1. TODO

## Tested

Not yet: the Blue Robotics version is not fully assembled (one machined part is still pending). No depth tests so far.

Datasheets and wiring: [docs/datasheets.md](../../docs/datasheets.md).
