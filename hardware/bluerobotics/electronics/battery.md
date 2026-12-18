# Battery pack – Blue Robotics version

The Blue Robotics version is powered by a custom Li-ion pack of 12 cylindrical 18650 cells
(replaces the 8× AA holder of SASe V2, which lasted only 1–2 double samples).

## Cells

| | |
|---|---|
| Cell | **Samsung INR18650-35E** (Li-ion, 18650, flat top, unprotected) |
| Source | [NKON – Samsung INR18650-35E](https://www.nkon.nl/de/samsung-inr18650-35e.html) |
| Quantity | 12 |
| Nominal voltage | 3.6 V |
| Charge voltage | 4.2 V |
| Discharge cut-off | 2.65 V (Samsung datasheet) |
| Capacity | 3400 mAh typical, 3350 mAh minimum (NKON listing) |
| Max. continuous discharge | 8 A |
| Size / mass | Ø 18.3 × 65 mm, approx. 48–49 g |

## Pack configuration

**4S3P** – 4 cells in series, 3 in parallel. The pack was **assembled by a specialist battery company**
(not built in-house); we recommend the same for anyone rebuilding the sampler.

Pack values, calculated from the cell data (not measured):

| | |
|---|---|
| Nominal voltage | 14.4 V (4 × 3.6 V) |
| Fully charged | 16.8 V (4 × 4.2 V) |
| Discharge cut-off | approx. 10.6 V (4 × 2.65 V) |
| Capacity | approx. 10 Ah (3 × 3350–3400 mAh) |
| Energy | approx. 145 Wh |
| Max. continuous current (cell limit) | 24 A (3 × 8 A) |
| Mass of the cells alone | approx. 580 g |

In the CAD assembly the pack appears as `battery_pack` / `battery_pack_12x` and sits on the two
round trays (`br_tray_battery`), held by three battery retainers (`br_retainer_battery`).

## Notes

- With approx. 145 Wh the pack is above the 100 Wh limit for Li-ion batteries in air travel:
  check the airline/shipping rules before taking the sampler on a plane or sending it.
- **Connector:** we used the same connector as on the battery of the HyFiVe system. This is not fixed:
  any connector suitable for the current can be used, as long as pack and electronics match.
- **Charging:** the pack is **not charged inside the sampler**. Take it out of the housing and charge it
  outside, only with a charger for 4S Li-ion (16.8 V).
- **No BMS:** the pack has no battery management system (BMS) built in. A separate charger is needed
  (not part of the BOM); use one that balances and protects 4S Li-ion packs.
- **Charger used:** an older Blue Robotics lithium (Li-polymer) battery charger, which is no longer on the market.
  Untested alternative for rebuilders: the current
  [Blue Robotics H6 PRO Lithium Battery Charger](https://discuss.bluerobotics.com/t/new-product-h6-pro-lithium-battery-charger/9081)
  may also work; we have not used it and do not plan to test it. If you use it, set it to Li-ion, 4S (4.2 V per cell),
  and read the Blue Robotics safety bulletin [TB08 H6 PRO fire risk](https://bluerobotics.com/wp-content/uploads/2023/10/Blue-Robotics-TB08-H6-PRO-FIRE-RISK.pdf) first.

## Open points (TODO)

- [x] BMS: none provided (separate charger needed)
- [ ] Wire gauge of the pack leads
- [x] Charger model used (old Blue Robotics Li-polymer charger, no longer available)
- [ ] Name of the specialist company (optional)
- [ ] Measured runtime: how many samples / litres per charge?
