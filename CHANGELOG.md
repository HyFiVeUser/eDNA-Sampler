# Changelog

Format based on [Keep a Changelog](https://keepachangelog.com/). The repository is released as a whole with [Semantic Versioning](https://semver.org/) tags (`v0.1.0`, …);
versions below 1.0 are alpha/prototype states. The sections after the release entry describe each part (`sase-v2`, `bluerobotics`, firmware, docs, upstream) in detail.

## [0.1.0] – 2026-12-18 – first public alpha
First public release, archived on Zenodo: doi:[10.5281/zenodo.25395909](https://doi.org/10.5281/zenodo.25395909). Contains everything listed in the sections below.
### Status
- Both hardware versions are prototypes. No depth tests yet: the last SASe V2 prototype leaked, the Blue Robotics version is not fully assembled. So far only sampling from a bucket.
### Known open work (see [TODO.md](TODO.md))
- Blue Robotics version: filter mount not designed yet
- Vendor models inside the assembly STEP files: redistribution not yet checked
- Remaining TODO rows in both `bom.csv` and TODO cells in `docs/comparison.md`
- Software guide: no app screenshots, SD-card way untested

## [docs] Documentation (both versions) – 2026-12-18
### Added
- `docs/datasheets.md`: links to manufacturer datasheets and schematics (OSBK, TI DRV8871, Pololu 25D, Williamson 100, Sylphium) and basic wiring
- Sylphium buffer syringe (manual preservation) and Sylphium links in both `bom.csv`
- Test status: no depth tests yet; SASe V2 used for sampling from a bucket

## [firmware] Firmware (both versions) – 2026-12-18
### Added
- OSBK firmware snapshot, unmodified, BSD-3-Clause: `firmware/osbk/fw-main` (mainboard m2) and `firmware/osbk/fw-interface` (interface board i2)
- Our pump program and module configuration in `firmware/Sensorfolder/` (motor 1 runs 40 min, starting 5 s after start-up; motor 2 not used)
- Software guide `docs/software_guide.md` (draft): setting the pumping time via OSBK app, SD card or USB upload

## [bluerobotics] Blue Robotics version – 2026-12-18
### Changed (compared to SASe V2)
- Housing (because the printed SASe V2 housing leaked): Blue Robotics 3" watertight enclosure (acrylic tube 240 mm, O-ring flanges, blank end cap) instead of printed end caps and glued tube
- Custom `br_end_cap_pump` (aluminium, machined from Blue Robotics blank end cap WTE3-M-END-CAP-R1) carries pump head, motor and switch; inner rail-and-tray frame (rails 115 mm)
- Electronics: unchanged from SASe V2 (OSBK m2 + i2), but only one DRV8871 driver since there is one pump
- Power: Li-ion pack 4S3P (12× Samsung INR18650-35E, 14.4 V nominal, approx. 10 Ah), assembled by a specialist company, instead of 8× AA
- Printed inner parts (motor sleeve, rails, trays, battery retainers) in PLA or ASA (FDM) instead of nylon powder bed; far fewer screws (5× M3 × 8 mm, 16× sheet metal screws 2.9 × 10.5 mm)
### Removed
- Second pump: back to one sampling pump (batteries could not support two). Preservation stays manual (purity concerns with an integrated preservative system)
### Added 2026-12-17
- Original Blue Robotics models (acrylic tubes 150–400 mm, O-ring flange, blank end cap, clamp) in `hardware/bluerobotics/cad/bluerobotics_original/` as fallback if the enclosure is not bought from Blue Robotics
- Download links to the manufacturer models of pump head (Williamson 100 series), motor (Pololu 25D 34:1) and switch (Blu-Sub M10) in `hardware/bluerobotics/cad/vendor_parts/README.md`
### Known issues
- Filter mount not designed yet (see TODO.md)

## [sase-v2] SASe V2 (adapted SASe; not to be confused with the original SASe versions) – 2026-12-18
### Changed (compared to SASe V3c)
- Lid, fixed and flanged end cap redrawn with corrected dimensions
- Acrylic tube instead of 3" PVC pipe
- Redesigned motor sleeves, battery housing and battery lid
- Lid, fixed and flanged end cap are printed in nylon (powder bed, fully solid) instead of SLA resin, inner parts and the filter holder were printed in PLA (FDM; ASA also possible)
- Preservative pump (99:1) replaced by a second 34:1 sampling pump: two samples in parallel; preservation done by hand
- External filter holder (`sase_filter_holder_base` + `sase_filter_holder_lid`) instead of the SASe sample cartridge
### Added
- M10 rotary on/off switch
- Electronics: OSBK m2 + i2 (v2.0, AWI) with two Hailege DRV8871 motor drivers instead of the SASe board / Teensy 3.5
- Power: 8× AA battery holder (as SASe) in the redesigned battery housing
- 2026-12-18: download links to the manufacturer models of pump head (Williamson 100 series), motor (Pololu 25D 34:1) and switch (Blu-Sub M10) in `hardware/sase-v2/cad/vendor_parts/README.md`
### Known issues
- Printed/glued housing parts (end caps, lid) leaked – main reason for moving to the Blue Robotics version
- 8× AA batteries last only 1–2 double samples

## [upstream] SASe V3c – 2021-09-10
Original design by Formel et al., imported unchanged into `upstream/sase-v3c/`.
### Added 2026-12-17
- Original STEP files of all 11 printed parts (`upstream/sase-v3c/cad/step/`, from Mendeley Data Version 4), with a table matching them to the STLs
- Note on the upstream SASeV4 firmware (Teensy 4.1 port, 2024), which is not copied
