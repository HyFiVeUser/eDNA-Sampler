# Vendor models (purchased parts)

The 3D models of the purchased parts are **not stored in this repository**: they remain the property of their manufacturers.
Download them from the manufacturers' websites:

| Part | Manufacturer | Download (official) | File to use | Product page | Qty in this version |
|---|---|---|---|---|---|
| 100-series peristaltic pump head | Williamson | [100_series_pump_head_only.zip](https://www.wmcpumps.com/user/cadfiles/100_series_pump_head_only.zip) (STEP, zipped) | `100_series_pump_head_only.STEP` | [wmcpumps.com – 100 series](https://www.wmcpumps.com/100-series-micro-peristaltic-pump) („100 Series Cad Files“) | 2 |
| 25D metal gearmotor 34:1, **without encoder** | Pololu | [25d-gearmotor-3d-models.zip](https://www.pololu.com/file/0J1113/25d-gearmotor-3d-models.zip) (STEP, all 25D variants) | `25d-metal-gearmotor-34-47.step` | [pololu.com – 25D gearmotor, resources](https://www.pololu.com/product/3204/resources) | 2 |
| M10 rotary on/off switch, aluminium | Blu-Sub | [Blu-Sub_M10_Rotary_On-Off_Switch_Alum.STEP](https://blu-sub.com/cdn/shop/files/Blu-Sub_M10_Rotary_On-Off_Switch_Alum.STEP) | `Blu-Sub_M10_Rotary_On-Off_Switch_Alum.STEP` | [blu-sub.com – M10 rotary switch](https://blu-sub.com/de/collections/subsea-switches-potentiometers/products/subsea-rotary-m10-on-off-switch) | 1 |

Notes:
- Pololu's zip holds 12 models (all gear ratios, with and without encoder); `25d-metal-gearmotor-34-47.step` covers 34:1 and 47:1.
- The models are also embedded in the assembly (`../step/*_assembly.step`, `../native/*.f3z`) for reference.
- Links checked 2026-12-18. The same list for the other version: [`../../../bluerobotics/cad/vendor_parts/`](../../../bluerobotics/cad/vendor_parts/).
