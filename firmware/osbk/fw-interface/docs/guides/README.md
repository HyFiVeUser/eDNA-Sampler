<heading>

<H1>Guide for OSBK firmware interface </H1>

</heading>

This guide provides information on the installation, development and debugging of the firmware. The basic installation instructions are included in the assembly-guides and manual.

**Contents**

[toc]

# Installation
The firmware is written in MicroPython so we need to flash the Micropython interpreter and upload the python source code.
The Pre-Packaged streamlines this process, but it can also be installed manually.

Additionally we need to tell the firmware which hardware it is running on. (see the "Programm the board_id fields" section below.)

If you are setting up a new combination of main and interface boards, it is best to start with the installation process of the interface board. Otherwise you might need to hold the *Reset Mcu* Button on the main board while flashing the interpreter or uploading the firmware or board-id. This is to prevent it from resetting the interface board, which can interrupt the installation process.

## Pre-Packaged image upload
We provide a full firmware image for every release, that contains the extended base micropython interpreter and the python source code.

### Getting the image
The latest released version can be downloaded at: [https://gitlab.awi.de/osbk/firmware/fw-interface/-/releases/permalink/latest/downloads/osbk-fw-interface/osbk-fw-interface.uf2](https://gitlab.awi.de/osbk/firmware/fw-interface/-/releases/permalink/latest/downloads/osbk-fw-interface/osbk-fw-interface.uf2)\
All released versions can be found at the release page: [https://gitlab.awi.de/osbk/firmware/fw-interface/-/releases](https://gitlab.awi.de/osbk/firmware/fw-interface/-/releases)
When downloading from the release page, get the image called "osbk-fw-interface".

### Uploading the image onto the interface-board
It is essentially the same process as in Raspberry Pis [documentation](https://www.raspberrypi.com/documentation/microcontrollers/micropython.html) for the Pico Boards.
- Connect the interface board to your computer via USB. The board needs to be powerd by a connected main-board, with USB-power or any other supply.
    - If the interface board was never programmed before it should show up as a storage device when connecting via USB.
    - If it doesn't, hold the *Flash IMCU* button while powering up the board.
- Drag-and-drop the `.uf2`-file of the MicroPython interpreter. This can take up to a minute. The storage device should disconnect and restart.
- Continue with the "Programm the board_id fields" section below

## Seperate upload
For a more manual approach, the micropython interpreter and the python source code can be uploaded seperatly. This applies mostly for developing environments with frequent changes to the code.

### Requirements
* Python for upload tools: [https://www.python.org/downloads/](https://www.python.org/downloads/)
* Any editor, e.g. Visual Studio Code: [https://code.visualstudio.com/download](https://code.visualstudio.com/download)

### Flashing the MicroPython interpreter
This is only needed the first time you want to install firmware on freshly produced interface boards, or if you want to update the interpreter.

#### Getting the image
The latest released version can be downloaded at: [https://gitlab.awi.de/osbk/firmware/fw-interface/-//-/releases/permalink/latest/downloads/osbk-fw-interface/osbk-fw-interface-base-no_filesystem.uf2](https://gitlab.awi.de/osbk/firmware/fw-interface/-//-/releases/permalink/latest/downloads/osbk-fw-interface/osbk-fw-interface.uf2)\
All released versions can be found at the release page: [https://gitlab.awi.de/osbk/firmware/fw-interface/-/releases](https://gitlab.awi.de/osbk/firmware/fw-interface/-/releases)
When downloading from the release page, get the image called "osbk-fw-interface-base-no_filesystem".

#### Uploading the image to the interface-board
Upload the image as described in the Pre-Packaged-image section.

### Uploading the firmware-project

- Clone this (fw-interface) repository.

- open the repository in a terminal (or your editor if it includes a terminal like Visual Studio Code).

- Connect the interface board via USB and power it with a connected main-board.

- Upload the firmware-project by executing the *upload_firmware.py* script: `python tools/upload_firmware.py`

    - If it is not able to detect the correct serial port, determine the right port and try again by providing the correct port `python tools/upload_firmware.py --port <port>`

- Continue with the "Programm the board_id fields" section below

## Programm the board_id fields
As all i-series boards are supported using a single firmware branch, the firmware needs to know about the specific board it runs on.
This is done by writing board specific information into a specific file in the flash file system.

This needs to be done the first time the firmware is uploaded or if you reflashed the micropython interpreter. 
The *upload_firmware.py* script keeps the board-id information but other firmware upload tools probably **overwrite this information**. If that happens the information also needs to be rewritten to the device after firmware-upgrades. 

The relevant information is printed on the board and consists of: "variant", "version_minor", "version_fix" and "batch".

To write it to the board, use the included programming tool:
```
python3 tools/board_id_writer.py [VARIANT] [VERSION_MINOR] [VERSION_FIX] [BATCH] --port [SERIAL DEVICE PATH OR COM PORT]
```
e.g.
```
python3 tools/board_id_writer.py purple 1 3 0 --port /dev/ttyUSB0
```

# Development
When developing the IMCU-Firmware or Sensor-Code, frequent changes in the code are normal and many iterations may need to be tested.
It is unfesible to wait for the ci pipeline to finish and upload the image or to upload the untested code into the hub (<hub.osbk.io>) and test it from there.
For those cases, one can use the script supplied in this repo to upload code to the IMCU and uns the following steps to test it.

## Preparations
- Clone this repo and open it up in an IDE or Editor. (we currently recommend VSCode, but any text editor will work)
- To get correct syntax highlighting and code completion for micropython install stubs into `./typings` (relative to project root) (see [https://micropython-stubs.readthedocs.io/en/main/11_install_stubs.html#install-to-typings-folder](https://micropython-stubs.readthedocs.io/en/main/11_install_stubs.html#install-to-typings-folder)):\
```
pip install -U micropython-rp2-rpi_pico-stubs==1.26.0.* --no-user --target ./typings
```
- Enable development mode on the MMCU (check out <https://gitlab.awi.de/osbk/firmware/fw-main/-/blob/main/docs/guides/README.md?ref_type=heads#development-mode>)
## Process
1. Apply any changes to the code you need (either the IMCU-Firmware or the Sensor-Code)
2. Upload the code from the src/ directory by executing the python script at `tools/upload_firmware.py`
3. Start a serial monitor on the IMCU's interface to see the output for debugging (we currently recommend the Serial Monitor Extention for VSCode, but any serial monitor will work)
4. Hit the reset button on the MMCU board, so it can rebuild it's connection with the IMCU board.
5. check if your changes have worked.
6. Stop the serial monitor (necessarry if you want to go into another iteration. Upload will not work while serial monitor is still running)
7. Repeat 🔁


# Debugging

## Reset board

- press the reset button (labled as "programming")
	- power-reset while keeping it pressed (usb-cable off and on)
- Repeat flashing the firmware

## Connection problems
Sometimes the connection fails (Pymakr suggesting safe-mode)
- remove and add device again
- disconnect / reconnect device
    - restart VSCode
    - remove power (mainboard USB)

