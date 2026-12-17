# Blue Robotics original parts (fallback)

Original 3D models of the Blue Robotics 3" watertight enclosure parts used in the Blue Robotics version,
as published by Blue Robotics. They are included as a **fallback**: if the parts should not (or cannot) be bought from
Blue Robotics, they can be made from these files (e.g. machined, cut or ordered from another supplier).

Files are **unchanged** from the vendor downloads; only the zip archives were unpacked and the files sorted into folders.

| Folder | Part | Part number (file) | Vendor package | Formats | Used in our build |
|---|---|---|---|---|---|
| [`acrylic_tube/`](acrylic_tube/) | Acrylic tube, 3" series, lengths 150 / 240 / 300 / 400 mm | `BR-102649-150/-240/-300/-400` Rev A | `WTE3_ACRYLIC_TUBES_BR-102649-XXX` | STEP, STL | 240 mm, 1× |
| [`flange/`](flange/) | O-ring flange, 3" series | `BR-100416` Rev C | `WTE3_FLANGE_RAILS_BR-100647` | STEP, STL | 2× |
| [`end_cap_blank/`](end_cap_blank/) | Blank end cap, 3" series | `WTE3-M-END-CAP-R1` | `WTE3_END_CAP_BLANK_BR-100949-999` | STEP, STL, IGES, SolidWorks (SLDPRT) | 2× (one closes the tube, one is the stock for `br_end_cap_pump`) |
| [`clamp/`](clamp/) | Enclosure clamp, 3" series | `BR-102678-003` Rev C | `WTE3_CLAMP_BR-102710-003` | STEP, STL | not yet; planned as mount for the filter holder (see [TODO.md](../../../../TODO.md)) |

Notes:
- Units: TODO check (Blue Robotics files are normally in mm).
- The O-rings, vent/plug and screws of the enclosure are standard parts and are not modelled here; see the
  Blue Robotics product pages for sizes.
- Machining drawing for the modified end cap: [`../../drawings/br_end_cap_pump_drawing_rev2.pdf`](../../drawings/br_end_cap_pump_drawing_rev2.pdf).

## License

© Blue Robotics. Blue Robotics released the designs of its original watertight enclosures (flange, tube and blank end cap,
2"/3"/4" series) under **Creative Commons Attribution 4.0 (CC BY 4.0)**, with attribution to Blue Robotics
([announcement](https://discuss.bluerobotics.com/t/our-original-watertight-enclosure-designs-are-now-open-source/12606)).
These files are **not** covered by this repository's CC BY-SA 4.0 license. For parts not named in that announcement
(e.g. the clamp) the rights stay with Blue Robotics.
Blue Robotics is not affiliated with and does not endorse this project.
