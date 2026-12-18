# Firmware

SASe V2 and the Blue Robotics version are both controlled by an **OSBK module** (Open Source Building Kit,
Alfred Wegener Institute): an **m2 mainboard** (ESP32-S3, firmware `fw-main`) and an **i2 interface board**
(RP2040 with MicroPython, firmware `fw-interface`). The pump control itself is a short MicroPython file
(`sensor_lib.py`) that runs on the interface board.

How to configure the pumping time and upload the code: **[docs/software_guide.md](../docs/software_guide.md)**.

## Contents

| Folder | What it is | Origin |
|---|---|---|
| [`Sensorfolder/`](Sensorfolder/) | `config.json` + `sensor_lib.py` for the eDNA sampler (pump control) | **our code** |
| [`osbk/fw-main/`](osbk/fw-main/) | OSBK mainboard firmware (C++, PlatformIO / ESP-IDF + Arduino) | OSBK, unmodified snapshot |
| [`osbk/fw-interface/`](osbk/fw-interface/) | OSBK interface board firmware (MicroPython) incl. `tools/upload_firmware.py` | OSBK, unmodified snapshot |

### `Sensorfolder/` (our code)

- `sensor_lib.py`: switches motor 1 (GPIO 11) on 5 s after the interface board starts and off again after
  `MOTOR_1_RUN_TIME_S` = 2400 s (40 min). Motor 2 (GPIO 10) is prepared but set to 0 s (not used).
  It runs **one** cycle per start of the interface board.
- `config.json`: OSBK module configuration. Defines two status parameters (`Motor-1`, `Motor-2`), sensor voltage 3.3 V
  and `sampleIntervalMs` = 1000 ms (the code is checked once per interval, so this is also the time resolution of
  motor on/off). All `mainMcu` network/credential fields are intentionally empty.

### `osbk/` (upstream snapshot)

Unmodified copies of the `main` branches of the OSBK firmware repositories, as downloaded by us:

- `fw-main`: https://gitlab.awi.de/osbk/firmware/fw-main – files dated 2026-08-26
- `fw-interface`: https://gitlab.awi.de/osbk/firmware/fw-interface – files dated 2026-06-15.
  Its `tools/upload_firmware.py` already contains the fix from the `develop` branch (July 2026).

They are kept here so the sampler can be rebuilt with exactly the firmware it was tested with.
For new builds, check the OSBK repositories and their [releases](https://gitlab.awi.de/osbk/firmware/fw-main/-/releases) first.

## License

- `osbk/`: © 2025 SOOP innovation platform, legally represented by the Alfred Wegener Institute, Helmholtz Centre
  for Polar and Marine Research (AWI). Licensed **BSD-3-Clause**, see [`osbk/fw-main/LICENSE.md`](osbk/fw-main/LICENSE.md).
  The `fw-interface` README states the same license; its `LICENSE.md` was not part of the downloaded snapshot.
- `Sensorfolder/`: CC BY-SA 4.0 like the rest of this repository (see [LICENSE](../LICENSE)).
