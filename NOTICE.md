# Attribution / Notice

This repository contains work derived from:

**SASe – Subsurface Automated Samplers for eDNA**
Nathan Formel, Ian C. Enochs, Christopher Sinigalliano, Sean R. Anderson, Luke R. Thompson.
"Subsurface automated samplers for eDNA (SASe) for biological monitoring and research."
*HardwareX* (2021). doi:10.1016/j.ohx.2021.e00239

Design files: Nathan Formel, "SASe", Mendeley Data, Version 2 (10 Sep 2021),
doi:10.17632/y3dgh36zt9.2; STEP files from Version 4 (31 May 2024), doi:10.17632/y3dgh36zt9.4. License: Creative Commons Attribution 4.0 International (CC BY 4.0),
https://creativecommons.org/licenses/by/4.0/

## What was taken from SASe

- `upstream/sase-v3c/` – an unmodified copy of the original files (firmware SASeV3c, STL, STEP, DXF, Gerber/drill files,
  bill of materials, build and operation instructions). Only macOS metadata files (`__MACOSX`, `.DS_Store`) were removed
  and the files were unzipped; `docs/bom.csv` is a CSV conversion of `BillofMaterials.docx`.
- `hardware/sase-v2/`, `hardware/bluerobotics/` – **modified** versions of the SASe design. The changes are listed in
  `CHANGELOG.md` and `docs/comparison.md`.

## Vendor models

The assembly files `hardware/*/cad/step/Assembly_*.step` and the Fusion 360 archives contain 3D models of purchased parts
(Blue Robotics, Pololu, Williamson, M10 switch) for reference only. They remain the property of their manufacturers and are
not covered by this repository's license.

Separate models of the pump head (Williamson 100 series), gearmotor (Pololu 25D 34:1) and M10 rotary on/off switch (Blu-Sub)
are not stored here; `hardware/*/cad/vendor_parts/README.md` links to the manufacturers' official downloads.

`hardware/bluerobotics/cad/bluerobotics_original/` holds unmodified original models of Blue Robotics 3" enclosure parts
(acrylic tube, O-ring flange, blank end cap, clamp) as a fallback for building the enclosure without buying it.
© Blue Robotics. The original watertight enclosure designs (flange, tube, blank end cap) were released by Blue Robotics under
CC BY 4.0 (https://discuss.bluerobotics.com/t/our-original-watertight-enclosure-designs-are-now-open-source/12606);
other parts in that folder remain the property of Blue Robotics. Not covered by this repository's license.

## Note on licenses

The Mendeley Data record states CC BY 4.0. The specifications table of the HardwareX article names
"Creative Commons Attribution-ShareAlike". To respect both statements, the derived work in this repository is
released under CC BY-SA 4.0 (which satisfies CC BY 4.0 and is itself a ShareAlike license).

The original authors are not affiliated with and do not endorse this project.

## Illustration

`docs/images/edna_sampling_illustration.png` (fisher lowering the eDNA sampler from a boat):
© Anne-Marie Schütz, Thünen Institute of Baltic Sea Fisheries. Licensed under CC BY-SA 4.0 like the rest of this repository.

## Other open-source components used (not modified, referenced only)

- **OSBK – Open Source Building Kit** (modules m2 and i2), Alfred-Wegener-Institut / Helmholtz Innovation Platform SOOP,
  https://gitlab.awi.de/osbk – hardware licensed CERN-OHL-P-2.0 (OSHWA certified, e.g. DE000168, DE000170).
  Used as the electronics of SASe V2 and the Blue Robotics version; design files are not copied into this repository.

## OSBK firmware

`firmware/osbk/fw-main/` and `firmware/osbk/fw-interface/` are unmodified snapshots of the OSBK firmware
(https://gitlab.awi.de/osbk/firmware/fw-main, https://gitlab.awi.de/osbk/firmware/fw-interface).
Copyright 2025 by SOOP innovation platform (soop-platform.earth), legally represented by Alfred Wegener Institute,
Helmholtz Centre for Polar and Marine Research (AWI). Licensed BSD-3-Clause (license text:
`firmware/osbk/fw-main/LICENSE.md`). Not covered by this repository's CC BY-SA 4.0 license.
`firmware/Sensorfolder/` (pump program and configuration) is our own work.
