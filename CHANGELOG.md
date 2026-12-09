# Changelog

Format based on [Keep a Changelog](https://keepachangelog.com/). Hardware versions are named `v1`, `v2`;
Git tags (e.g. `hw-v1.0`, `hw-v2.0`) mark the published state of each version.

## [v2] "Blue Robotics version" – <YYYY-MM-DD>
### Changed (compared to v1)
- Housing (because the printed v1 housing leaked): Blue Robotics 3" watertight enclosure (acrylic tube 240 mm, O-ring flanges, blank end cap) instead of printed end caps and glued tube
- Custom `br_end_cap_pump` (aluminium, machined from Blue Robotics blank end cap WTE3-M-END-CAP-R1) carries pump head, motor and switch; inner rail-and-tray frame (rails 115 mm)
- Electronics: unchanged from v1 (OSBK m2 + i2), but only one DRV8871 driver since there is one pump
- Power: 12-cell battery pack instead of 8× AA
### Removed
- Second pump: back to one sampling pump (batteries could not support two). Preservation stays manual (purity concerns with an integrated preservative system)
### Known issues
- Filter mount not designed yet (see TODO.md)

## [v1] adapted SASe – <YYYY-MM-DD>
### Changed (compared to SASe V3c)
- Lid, fixed and flanged end cap redrawn with corrected dimensions
- Clear acrylic tube instead of 3" PVC pipe (TODO: confirm)
- Redesigned motor sleeves, battery housing and battery lid
- Printed in nylon (powder bed, fully solid) instead of SLA resin
- Preservative pump (99:1) replaced by a second 34:1 sampling pump: two samples in parallel; preservation done by hand
- External filter holder (`sase_filter_holder_base` + `sase_filter_holder_lid`) instead of the SASe sample cartridge (TODO: confirm)
### Added
- M10 rotary on/off switch
- Electronics: OSBK m2 + i2 (v2.0, AWI) with two Hailege DRV8871 motor drivers instead of the SASe board / Teensy 3.5
- Power: 8× AA battery holder (as SASe) in the redesigned battery housing
### Known issues
- Printed/glued housing parts (end caps, lid) leaked – main reason for moving to v2
- 8× AA batteries last only 1–2 double samples

## [upstream] SASe V3c – 2021-09-10
Original design by Formel et al., imported unchanged into `upstream/sase-v3c/`.
