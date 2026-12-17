# Vendor models (purchased parts)

Original 3D models of the purchased parts used in this version, as downloaded from the manufacturers.
They are included so the assembly can be rebuilt and checked in any CAD tool without the Fusion 360 archive.
Files are **unchanged** (original file names); only the Pololu zip archive was unpacked and the variant that is used was kept.

| Folder | Part | File | Manufacturer | Qty in this version |
|---|---|---|---|---|
| [`pump/`](pump/) | 100-series peristaltic pump head | `100_series_pump_head_only.STEP` | Williamson | 2 |
| [`motor/`](motor/) | 25D metal gearmotor 34:1 **without encoder** | `25d-metal-gearmotor-34-47.step` | Pololu | 2 |
| [`switch/`](switch/) | M10 rotary on/off switch, aluminium | `Blu-Sub_M10_Rotary_On-Off_Switch_Alum.STEP` | Blu-Sub | 1 |

Notes:
- Pololu's model `25d-metal-gearmotor-34-47` covers the 34:1 and 47:1 gear ratios (same outer geometry).
  Models of the other ratios and of the encoder versions are available from Pololu (25D gearmotor product pages) and are not included.
- The same three files are also in [`../../../bluerobotics/cad/vendor_parts/`](../../../bluerobotics/cad/vendor_parts/).
- Units: TODO check (STEP files carry their own units; normally mm).

## License

These models remain the property of their manufacturers (Williamson, Pololu, Blu-Sub). They are provided for reference
only and are **not** covered by this repository's CC BY-SA 4.0 license. The manufacturers are not affiliated with and do not
endorse this project.
