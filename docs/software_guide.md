# Software guide – setting the pumping time

> **Draft.** Steps marked **TODO** still need to be checked on real hardware.

Both versions (SASe V2 and Blue Robotics) use the OSBK module (m2 mainboard + i2 interface board) to switch the
pump motor(s) via the DRV8871 motor driver(s). What the pump does is defined by two files on the interface board:

- `sensor_lib.py`: the pump program (when the motor turns on and for how long),
- `config.json`: the module configuration (names of the reported values, interval, sensor voltage).

Our versions of both files are in [`firmware/Sensorfolder/`](../firmware/Sensorfolder/). There are three ways to get
them onto the module:

| Way | Needs | Use it for |
|---|---|---|
| [A. OSBK app](#a-osbk-app) | smartphone with the OSBK app | normal use, changing the pumping time in the field |
| [B. SD card](#b-sd-card) | micro SD card | changing the code without a computer toolchain |
| [C. Source code + USB](#c-source-code--usb-upload) | computer, 2 USB-C cables, Python, VS Code + PlatformIO | development, testing, first setup |

## What the pump program does

[`sensor_lib.py`](../firmware/Sensorfolder/sensor_lib.py), as used in our deployments:

1. When the interface board starts, it waits `WAIT_BEFORE_START_S` = 5 s.
2. Motor 1 (pin 11) runs for `MOTOR_1_RUN_TIME_S` = 2400 s (**40 min**), then stops.
3. Motor 2 (pin 10) is prepared but not used (`MOTOR_2_RUN_TIME_S` = 0). Set a time > 0 to run a second pump
   (SASe V2 has two pumps).
4. After the cycle the motors stay off until the module is restarted.

The motor states are reported to the mainboard as the parameters `Motor-1` and `Motor-2` (`1` = on, `0` = off),
so they appear in the app and in the logged data.

**To change the pumping time**, edit only these lines at the top of `sensor_lib.py`:

```python
WAIT_BEFORE_START_S = 5      # delay after start, in seconds
MOTOR_1_RUN_TIME_S = 2400    # pumping time motor 1, in seconds (2400 s = 40 min)
MOTOR_2_RUN_TIME_S = 0       # pumping time motor 2, in seconds (0 = not used)
```

In `config.json`, `sampleIntervalMs` (1000 ms) sets how often the program is checked, i.e. the time resolution of
switching the motors. Do not set it much lower. `sensorVoltage` must stay at 3.3 V.

## A. OSBK app

The eDNA sampler is added as a device in the OSBK app, where the pumping duration can be configured.
General set-up of an OSBK module with the app: [OSBK set-up guide](https://gitlab.awi.de/osbk/documentation/manuals/-/blob/main/docs/guides/set-up_guide.md).

- **TODO:** step-by-step with screenshots (add device, where the duration is set, how it is sent to the module).

Note: a configuration sent from the app (or SD card) replaces the files on the interface board. Changes uploaded
via way C are overwritten the next time a configuration is sent from the app.

## B. SD card

The mainboard reads a configuration from the SD card (see the
[fw-main guide](../firmware/osbk/fw-main/docs/guides/README.md#configuring-via-sd-card)):

1. Copy `config.json` and `sensor_lib.py` (edited as above) into the **root** of the SD card
   (next to an existing `measurements/` folder, if there is one).
2. Insert the card into the mainboard, or restart the module with the card inserted.
3. The module takes over the configuration, overwrites the active one and **deletes the files from the card**.

The SD card sits on the mainboard. According to the fw-main code, the mainboard then passes the files on to the
interface board by itself, over the same serial link the app uses:

- `fw-main/src/sd_card_handler_task.cpp`, `checkForConfig()`: copies `*.py` from the card to the mainboard flash
  (`/imcu-code/`) and hands `config.json` to the config task; deletes both on the card.
- `fw-main/src/interface_mcu_uart_task.cpp`, `checkForNewConfiguration()` → `markPendingTransfer()`.
- `fw-main/src/imcu_code_transfer_controller.cpp`, `updateTransferState()`: sends `config.json` and every file named
  in `pythonFileNames` to the interface board, then resets it.
- `fw-interface/src/mmcu_uart.py` (`UART_HEADER_SENSOR_CODE`): the interface board writes the files to `Sensorfolder/`.

So `config.json` must be on the card too (`.py` files alone start no transfer), and `sensor_lib.py` must be listed in
`pythonFileNames`. After new sensor code is sent, the mainboard archives the measurements stored so far on the SD card and starts a new set (`ARCHIVE_INSTEAD_OF_DELETE_FILES = true` in `fw-main/src/storage/sd_measurement_storage.h`).

- **TODO:** test this way with the eDNA sampler (so far only checked in the code).

## C. Source code + USB upload

This uploads the interface board firmware together with our `Sensorfolder` directly from a computer.
Based on the OSBK guides ([fw-interface](../firmware/osbk/fw-interface/docs/guides/README.md),
[fw-main](../firmware/osbk/fw-main/docs/guides/README.md)) and our own experience with the OSBK developers.

### Requirements

- Python 3.11–3.13: https://www.python.org/downloads/
- Visual Studio Code with the PlatformIO extension (or another IDE with PlatformIO)
- 2 USB-C data cables

### Step 1 – prepare the files

1. Use the firmware from [`firmware/osbk/`](../firmware/osbk/) (or a fresh clone from https://gitlab.awi.de/osbk).
2. Copy the folder [`firmware/Sensorfolder/`](../firmware/Sensorfolder/) into `fw-interface/src/`, so that you have
   `fw-interface/src/Sensorfolder/config.json` and `fw-interface/src/Sensorfolder/sensor_lib.py`.
   (The folder name must be exactly `Sensorfolder`; it is git-ignored in the OSBK repository.)
3. Edit the pumping time in `src/Sensorfolder/sensor_lib.py` (see above).

### Step 2 – connect

1. Connect main- and interface board with the connector clamps.
2. Connect **both** boards to the computer with USB-C cables: the mainboard for power and its serial monitor,
   the interface board for the upload.

### Step 3 – development mode on the mainboard

Without development mode the mainboard may reset the interface board during the upload.

1. Open `fw-main` in VS Code as a PlatformIO project.
2. Open the serial monitor of the mainboard (PlatformIO: *General → Monitor*, 115200 baud).
3. Type `dev_mode on` + Enter. Answer: `Development mode changed to ACTIVE`; the **red LED** is on.
4. **Close the serial monitor again.** The upload fails while any serial monitor is open, also the one of the mainboard.

The mainboard firmware itself only needs to be flashed (PlatformIO: *General → Upload*) when the board is new or the
firmware is updated. Since fw-main v0.3.0 the default environment is `esp32s3release`; m1/m2 boards v1.2 or lower use
`esp32release`.

### Step 4 – upload to the interface board

The upload script is part of **`fw-interface`**, not `fw-main`: `fw-interface/tools/upload_firmware.py`
(in this repository: [`firmware/osbk/fw-interface/tools/upload_firmware.py`](../firmware/osbk/fw-interface/tools/upload_firmware.py)).
`fw-main` is only used for the mainboard (serial monitor, `dev_mode`, flashing the mainboard).

Open a terminal **in the `fw-interface` folder** (not in `fw-main`) and run:

```
python tools/upload_firmware.py
```

- If the port is not found: `python tools/upload_firmware.py --port COM5` (Windows) or `--port /dev/ttyACM0` (Linux).
- `--clear` deletes the old files on the board first (keeps `board_id.json`).
- The script creates its own Python environment with `mpremote` on first use. At the end it prints `Upload successfull.`

### Step 5 – restart and check

1. Press the reset button on the mainboard so it reconnects to the interface board.
2. Optional: open a serial monitor on the interface board to see `Turn motor 1` / `Stop motor 1`.
   Close it again before the next upload.
3. **Before field use:** open the mainboard serial monitor, type `dev_mode off` (red LED goes off), close the monitor.

- **TODO:** confirm which serial monitor shows the motor messages, and whether the mainboard reset is enough or a
  power cycle is needed.

## Troubleshooting

| Problem | What to check |
|---|---|
| `upload_firmware.py` not found | It is in `fw-interface/tools/`, not in `fw-main`. Run it from the `fw-interface` folder. |
| Upload stops at once / no connection | Close **every** serial monitor (also on the mainboard). Mainboard powered and in `dev_mode`? Give the port with `--port`. |
| Interface board shows up as a USB drive | MicroPython is missing. Install the image (below), then write the board ID, then upload again. |
| Board keeps resetting / USB drive disappears while flashing | The mainboard resets the interface board: switch on `dev_mode`, or hold *Reset MCU* on the mainboard. |
| Messages arrive less often than expected | `sampleIntervalMs` in `config.json`. |
| Only ~1 V at the outputs | **Open issue**, cause unknown (seen 2026-08). Not enough for the motor driver. |

### Reinstall the interface board completely

1. Download `osbk-fw-interface.uf2` from the
   [fw-interface releases](https://gitlab.awi.de/osbk/firmware/fw-interface/-/releases).
2. Flash mode: **hold the Flash button (under terminal 10), press the Reset button (under terminal 1) briefly,
   release Flash.** Less than one second is enough. The board appears as a USB drive.
3. Drag the `.uf2` file onto the drive. It disconnects and restarts after up to a minute.
4. Write the board ID (printed on the board). For our i2 v2.0, batch 0:
   ```
   python tools/board_id_writer.py i2 2 0 0 --port <port>
   ```
5. Upload the code as in step 4.

The mainboard has its own board ID (`fw-main/tools/board_id/board_id_writer.py`), stored in a separate partition that
a normal firmware flash does not overwrite.
