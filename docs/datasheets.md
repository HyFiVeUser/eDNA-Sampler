# Datasheets and schematics

Datasheets and schematics of the purchased parts are published by their manufacturers. They are copyrighted and
are **not stored in this repository**; use the links below (checked 2026-12-18).

| Part | Used in | Datasheet / schematic |
|---|---|---|
| OSBK m2 mainboard v2.0, i2 interface board v2.0 (AWI) | both versions | schematics and design files: https://gitlab.awi.de/osbk |
| Motor driver chip TI DRV8871 (on the Hailege DRV8871 board) | both versions | product page https://www.ti.com/product/DRV8871, datasheet https://www.ti.com/lit/ds/symlink/drv8871.pdf |
| Pololu 25D metal gearmotor 34:1 LP 12V, without encoder (item #3252) | both versions | product page https://www.pololu.com/product/3252, datasheet https://www.pololu.com/file/0J1829/pololu-25d-metal-gearmotors.pdf |
| Williamson 100-series peristaltic pump head | both versions | https://www.wmcpumps.com (datasheet "100 SERIES pump head only"; CAD: see `hardware/*/cad/vendor_parts/README.md`) |
| X-ring AS568-007, chloroprene (CR) 70 Shore A (motor shaft seal) | both versions | Arcus, https://www.o-ring.de/ |
| Sylphium filter | both versions | https://sylphium.com/article-page/?apn=17 |
| Sylphium buffer syringe (preservation) | both versions | https://sylphium.com/article-page/?apn=33 |
| Blu-Sub M10 rotary on/off switch | both versions | see `hardware/*/cad/vendor_parts/README.md` |
| Samsung INR18650-35E cells | Blue Robotics | see [`hardware/bluerobotics/electronics/battery.md`](../hardware/bluerobotics/electronics/battery.md) |

## Wiring

- Interface board i2 pin **11** → DRV8871 board input for motor 1, pin **10** → motor 2 (SASe V2 only),
  as set in [`firmware/Sensorfolder/sensor_lib.py`](../firmware/Sensorfolder/sensor_lib.py).
- DRV8871 board outputs → Pololu motor; DRV8871 power input ← battery via the M10 switch.
- Wiring details of each board: see the manufacturers' schematics above.
