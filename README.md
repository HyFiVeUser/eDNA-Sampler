# PrimePrevention – an eDNA sampler based on SASe

[![DOI](https://zenodo.org/badge/DOI/10.5281/zenodo.25395908.svg)](https://doi.org/10.5281/zenodo.25395908)

> **Alpha (v0.1.0).** Both versions are working prototypes, but not yet tested at depth. Open work is listed in [TODO.md](TODO.md); entries marked **TODO** still need to be filled in.

A low-cost, autonomous, submersible water sampler that filters a set volume of water through a Sylphium filter, derived from the open-source SASe sampler.

<p align="center">
   <img src="docs/images/edna_sampling_illustration.png" alt="Illustration: a fisher lowers the eDNA sampler on a line from a boat; DNA fragments in the water are shown magnified" width="600">
</p>

*Use case: the sampler is lowered on a line from a boat and filters seawater; the filter collects environmental DNA (eDNA) shed by organisms in the water. Illustration: Anne-Marie Schütz, Thünen Institute of Baltic Sea Fisheries.*

![Blue Robotics assembly](hardware/bluerobotics/images/br_assembly.png)

## Which version should I use?

| | Use it if … | Status |
|---|---|---|
| **[Blue Robotics version](hardware/bluerobotics/)** – Blue Robotics enclosure, OSBK electronics | you want a more robust and commercially available solution | prototype |
| **[SASe V2](hardware/sase-v2/)** – adapted SASe | you want to stay close to the original SASe, but with metric screws and a revised design | prototype |
| **[Original SASe V3c](upstream/sase-v3c/)** | you want the unmodified upstream design for comparison | upstream, unchanged |

A full side-by-side comparison is in **[docs/comparison.md](docs/comparison.md)**. The history of changes is in **[CHANGELOG.md](CHANGELOG.md)**.

## What is different from SASe?

**Naming.** *SASe V2* is our further development of the original SASe (whose latest published version is V3c). It is **not** an earlier version of the original. The *Blue Robotics version* was built after SASe V2.

**Why two versions?** SASe V2 stays close to SASe with 3D-printed end caps and lid. In our builds these printed, glued housing parts leaked and were the main source of uncertainty, so the Blue Robotics version moved to an off-the-shelf Blue Robotics enclosure. The printed housing could in principle be made watertight with a revised design (e.g. sealing surfaces, O-ring grooves, print process); see [TODO.md](TODO.md) if you want to take this on.

- Rebuilt housing parts (lid, fixed and flanged end cap, battery housing and lid) with corrected dimensions, because original SASe parts were only available as STL meshes and had no native CAD source (before v4.0). All parts are now available as STEP files (neutral exchange format) and native Fusion 360 files.
- All Screws were changed to metric M3 or M4, because the original SASe used a mix of imperial and metric screws.
- Switched to OSBK-Microcontroller (m2 mainboard v2.0) with two Hailege DRV8871 motor drivers, because the original SASe used a Teensy 3.5 with a custom PCB, which were not available and the connection with OSBK was a PrimePrevention Project requirement.
   - The Controller is actually quite exchangeable. You basically need a microcontroller that counts the seconds to run the pumps for a certain time and sends a signal to the H-Bridges to run the motors.
- Inner Chassis was rebuilt to fit the new electronics and battery holder, because the original SASe chassis was designed for the SASe electronics and battery holder.
- Urine bag to collect water from the filter, to make sure that the correct amount of water is collected.


## Quick start

1. Pick a version (table above) and open its folder, e.g. [`hardware/bluerobotics/`](hardware/bluerobotics/).
2. Order the parts from the version's `bom.csv`. Shops and suppliers named there are only examples: buy standard parts (screws, O-/X-rings, tubing, connectors, batteries) locally or from a national supplier.
3. Print / cut the parts:
   - 3D prints: `print/stl/` (print settings in the version's README)
   - Editable CAD: `cad/step/` (neutral STEP), native files in `cad/native/`
4. Build following `hardware/<version>/README.md` (and, where unchanged, the original [build instructions](upstream/sase-v3c/docs/BuildInstructions.pdf)).
5. Set the pumping time and load the code onto the OSBK module as described in the **[software guide](docs/software_guide.md)** (firmware in [`firmware/`](firmware/)); otherwise follow the original [operation instructions](upstream/sase-v3c/docs/OperationInstructions.pdf).

## Repository layout

```
├── README.md            ← you are here
├── LICENSE              ← CC BY-SA 4.0 (see "License")
├── NOTICE.md            ← attribution to the original SASe authors
├── CITATION.cff         ← how to cite this work (and SASe)
├── CHANGELOG.md         ← what changed, version by version
├── TODO.md              ← open work
├── docs/
│   ├── comparison.md    ← SASe vs. SASe V2 vs. Blue Robotics, side by side
│   ├── software_guide.md ← set the pumping time, upload code to the OSBK module
│   ├── datasheets.md    ← links to datasheets/schematics of purchased parts, wiring
│   └── images/
├── hardware/
│   ├── sase-v2/         ← SASe V2, same layout as bluerobotics/
│   └── bluerobotics/
│       ├── README.md    ← build notes for this version
│       ├── bom.csv      ← bill of materials
│       ├── cad/native/  ← source files (Fusion 360)
│       ├── cad/step/    ← neutral exchange format, open in any CAD tool
│       ├── print/stl/   ← ready-to-print meshes
│       ├── electronics/ ← PCB/Gerber/wiring, if changed
│       └── images/
├── firmware/
│   ├── Sensorfolder/    ← our pump program (sensor_lib.py) + OSBK config.json
│   └── osbk/            ← snapshot of the OSBK firmware (fw-main, fw-interface), BSD-3-Clause
└── upstream/sase-v3c/   ← unmodified original SASe files, for reference
```

## Credits and origin
This repository is the result of our work in the Project PrimePrevention, part of the MareXtreme-Mission from the German Marine Research Alliance. This Project and Mission have been funded by the Federal Ministry of Research, Technology and Space.

<p align="center">
   <img src="docs/images/logos/logo_prime_prevention.svg" alt="PrimePrevention Project Logo" height="80">&nbsp;&nbsp;&nbsp;&nbsp
   <img src="docs/images/logos/logo_marextreme.svg" alt="MareXtreme Mission Logo" height="80">&nbsp;&nbsp;&nbsp;&nbsp
   <img src="docs/images/logos/logo_bmftr.svg" alt="Funding Ministry of Research, Technology and Space" height="80">
</p>
<p align="center">
   <img src="docs/images/logos/logo_dam_referenz.svg" alt="DAM-Mission Logo" height="50">
</p>
   



This project is a derivative of **SASe – Subsurface Automated Samplers for eDNA** by Nathan Formel, Ian C. Enochs, Christopher Sinigalliano, Sean R. Anderson and Luke R. Thompson (NOAA AOML), published in *HardwareX* (2021), doi:[10.1016/j.ohx.2021.e00239](https://doi.org/10.1016/j.ohx.2021.e00239). Original design files: Mendeley Data, doi:[10.17632/y3dgh36zt9.2](https://doi.org/10.17632/y3dgh36zt9.2), licensed CC BY 4.0. Details in [NOTICE.md](NOTICE.md).

The original authors are not affiliated with and do not endorse this project.

## License

All hardware designs, documentation and code in this repository are released under **[CC BY-SA 4.0](LICENSE)** unless a file says otherwise. Files in `upstream/` remain under their original CC BY 4.0 license. The OSBK firmware in `firmware/osbk/` remains under its original BSD-3-Clause license.

## Citation

If you use this design, please cite both this repository (see [CITATION.cff](CITATION.cff)) and the original SASe paper.

The releases are archived on Zenodo:
- all versions (always resolves to the latest): doi:[10.5281/zenodo.25395908](https://doi.org/10.5281/zenodo.25395908)
- v0.1.0: doi:[10.5281/zenodo.25395909](https://doi.org/10.5281/zenodo.25395909)

> Mahler, M., & Hermann, A. (2026). *PrimePrevention: an eDNA sampler based on SASe* (v0.1.0). Zenodo. https://doi.org/10.5281/zenodo.25395909

## Contact
If you have any issues or questions please contact Andreas Hermann or Sascha Winkler, Thuenen Institute of Baltic Sea Fisheries. Write us at hyfive@thuenen.de or open an issue
