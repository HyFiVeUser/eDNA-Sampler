# To do

Open work before the repository is published. Tick items off as they are done.

## Design
- [ ] **V2: design the filter mount** (Sterivex/Sylphium holder, tubing, check valves) – not in the CAD assembly yet
- [x] V1: decide which of the two `Battery_Housing_redesigned` files is current (v2 in assembly; lid checked)

- [ ] Optional / for contributors: revise V1 printed housing parts so they are watertight (sealing surfaces, O-ring grooves, print process)

## Files to export (Fusion 360)
- [x] V1: assembly as STEP, every custom part as STEP + STL
- [x] V2: assembly as STEP, every custom part as STEP + STL
- [ ] Optional: clearer file names (typos `Sylphium_fliter…`, `Batteriehalturung`; German/English mix)
- [ ] Check that vendor models inside `Assembly_V1/V2.step` (Blue Robotics, Pololu, Williamson, switch) may be redistributed, otherwise replace them with simple placeholders
- [ ] Renders / photos of both versions as built

## Documentation
- [x] Print settings (nylon, powder bed, solid)
- [x] V2: `EndCap_Pump` = aluminium, machined from Blue Robotics blank end cap
- [x] V1: two 34:1 motors
- [ ] V2: machining drawing for `EndCap_Pump` (PDF from Fusion) – helpful for workshops
- [ ] Fill remaining TODO rows in both `bom.csv` (screws, tubing, connectors, sources, prices)
- [ ] `docs/comparison.md`: fill remaining TODO cells
- [ ] V2: document the manual preservation procedure (product, volume, timing)
- [ ] V2: wiring diagram OSBK ↔ DRV8871 ↔ motor, battery, switch
- [ ] Firmware: where is the code for the OSBK version? Add to `firmware/` or link
- [ ] Field/lab test results (depth, volume accuracy, deployments)
- [ ] Project name, authors, contact; fill `CITATION.cff`
- [ ] Replace `LICENSE` placeholder with full CC BY-SA 4.0 text
