# To do

Open work before the repository is published. Tick items off as they are done.

## Design
- [ ] **V2: design the filter mount** (Sterivex/Sylphium holder, tubing, check valves) – not in the CAD assembly yet
- [x] V1: decide which of the two `sase_chassis` files is current (v2 in assembly; lid checked)

- [ ] Optional / for contributors: revise V1 printed housing parts so they are watertight (sealing surfaces, O-ring grooves, print process)

## Files to export (Fusion 360)
- [x] V1: assembly as STEP, every custom part as STEP + STL
- [x] V2: assembly as STEP, every custom part as STEP + STL
- [x] Consistent English file names (`sase_…` for V1, `br_…` for V2)
- [ ] Rename the components in Fusion the same way, so future exports match
- [ ] Check that vendor models inside `sase_assembly/V2.step` (Blue Robotics, Pololu, Williamson, switch) may be redistributed, otherwise replace them with simple placeholders
- [ ] Renders / photos of both versions as built

## Documentation
- [x] Print settings (nylon, powder bed, solid)
- [x] V2: `br_end_cap_pump` = aluminium, machined from Blue Robotics blank end cap
- [x] V1: two 34:1 motors
- [x] V2: machining drawing for `br_end_cap_pump` (rev. 2)
- [ ] Fill remaining TODO rows in both `bom.csv` (screws, tubing, connectors, sources, prices)
- [ ] `docs/comparison.md`: fill remaining TODO cells
- [ ] V2: document the manual preservation procedure (product, volume, timing)
- [ ] V2: wiring diagram OSBK ↔ DRV8871 ↔ motor, battery, switch
- [ ] Firmware: where is the code for the OSBK version? Add to `firmware/` or link
- [ ] Field/lab test results (depth, volume accuracy, deployments)
- [ ] Project name, authors, contact; fill `CITATION.cff`
- [x] Replace `LICENSE` placeholder with full CC BY-SA 4.0 text
