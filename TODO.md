# To do

Open work after the first public alpha (v0.1.0). Tick items off as they are done.

## Design
- [ ] **Blue Robotics: design the filter mount** (Sterivex/Sylphium holder, tubing, check valves) – not in the CAD assembly yet
    - Optional: Use the existing SASe V2 filter holder as a starting point (see `sase_filter_holder_base` + `sase_filter_holder_lid` in `hardware/sase-v2/cad/step/`), and mount these to a bluerobotics Clamp (see `hardware/bluerobotics/cad/bluerobotics_original/clamp/BR-102678-003_RevC.STEP`).
- [x] SASe V2: decide which of the two `sase_chassis` files is current (Fusion file version 2 is in the assembly; lid checked)

- [ ] Optional / for contributors: revise SASe V2 printed housing parts so they are watertight (sealing surfaces, O-ring grooves, print process)

## Files to export (Fusion 360)
- [x] SASe V2: assembly as STEP, every custom part as STEP + STL
- [x] Blue Robotics: assembly as STEP, every custom part as STEP + STL
- [x] Consistent English file names (`sase_…` for SASe V2, `br_…` for Blue Robotics)
- [x] Rename the components in Fusion the same way (only `acrylic_window` still has its old name in Fusion; the export script renames it)
- [ ] Check that vendor models inside `sase_assembly.step` / `br_assembly.step` (Blue Robotics, Pololu, Williamson, switch) may be redistributed, otherwise replace them with simple placeholders
- [x] Renders / photos of both versions as built (`images/photos/`)

## Documentation
- [x] Print settings (nylon, powder bed, solid)
- [x] Blue Robotics: `br_end_cap_pump` = aluminium, machined from Blue Robotics blank end cap
- [x] SASe V2: two 34:1 motors
- [x] Blue Robotics: machining drawing for `br_end_cap_pump` (rev. 2)
- [ ] Fill remaining TODO rows in both `bom.csv` (screws, tubing, connectors, sources, prices) – in progress
- [ ] `docs/comparison.md`: fill remaining TODO cells
- [x] Preservation: manual, with a separate Sylphium buffer syringe (both versions; in both `bom.csv`)
- [x] Datasheets / schematics: links to the manufacturers in `docs/datasheets.md`
- [x] Firmware: OSBK firmware snapshot + pump program in `firmware/`
- [ ] Optional / for contributors: software guide – app screenshots, test the SD-card way
- [ ] Field/lab test results: no depth test yet (last prototype leaked; Blue Robotics version not fully assembled yet). So far only sampling from a bucket
- [x] Project name, authors; `CITATION.cff` filled
- [x] Contact (README, section Contact; also in `CITATION.cff`)
- [ ] Optional: ORCID iDs of the authors in `CITATION.cff`
- [x] Replace `LICENSE` placeholder with full CC BY-SA 4.0 text
