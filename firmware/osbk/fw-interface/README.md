[![pipeline status](https://gitlab.awi.de/osbk/firmware/fw-interface/badges/main/pipeline.svg)](https://gitlab.awi.de/osbk/firmware/fw-interface/-/commits/main)
[![Latest Release](https://gitlab.awi.de/osbk/firmware/fw-interface/-/badges/release.svg)](https://gitlab.awi.de/osbk/firmware/fw-interface/-/releases)

# OSBK firmware interface

The OSBK interface firmware is the generic firmware required for all interface-boards. This repository provides everything required for the reproduction of the interface firmware. 

Within this README you will find the basic installation instructions. The repository provides further guides for building from source, development and troubleshooting, starting with the [firmware guide for developers](/docs/guides/README.md).

# Instructions

**If you are setting up a new combination of main and interface boards, it is best to start with the installation process of the interface board.** 

The firmware is written in MicroPython so we need to flash the Micropython interpreter and upload the python source code. We provide a full firmware image for every release, that contains the extended base micropython interpreter and the python source code.

## Requirements
* Python for upload tools: [https://www.python.org/downloads/](https://www.python.org/downloads/)
* Micropython PICO (v1.26.0) [https://micropython.org/download/RPI_PICO/](https://micropython.org/download/RPI_PICO/)

## Connect the interface-board
Connect the main- and interface-board using the connector clamps. Plug a a power supply to the mainboard via the USB-C port (see Image 1). Connect the interface-board with a computer using the USB-c port (see Image 2). This ensures power supply and data connection for the interface-board. 

<img src=docs/media/m2_3d_v1.png width="300"> <img src=docs/media/i2_3d_v1.png width="300">

*Image 1 (left): Example for power and data connection on the m2*  
*Image 2 (right): Example for power and data connection on the i2*

## Getting the image
The latest release can be found at the release page: [https://gitlab.awi.de/osbk/firmware/fw-interface/-/releases](https://gitlab.awi.de/osbk/firmware/fw-interface/-/releases)
Download the "osbk-fw-interface-vX.X.X.uf2" from the release files to get the full image (e.g. "osbk-fw-interface-v0.1.5.uf2").

### Uploading the image onto the interface-board
It is essentially the same process as in Raspberry Pis [documentation](https://www.raspberrypi.com/documentation/microcontrollers/micropython.html) for the Pico Boards.
- Connect the interface board to your computer (see above)
    - If the interface board was never programmed before it should show up as a storage device when connecting via USB.
    - If it doesn't, hold the *Flash IMCU* button while powering up the board.
- Drag-and-drop the `.uf2`-file of the MicroPython interpreter. This can take up to a minute. The storage device should disconnect and restart.

## Programm the board_id fields
As all i-series boards are supported using a single firmware branch, the firmware needs to know about the specific board it runs on. This is realised by writing board specific information into a file in the flash file system.

This needs to be done the first time the firmware is uploaded or if you reflashed the micropython interpreter. The *upload_firmware.py* script keeps the board-id information but other firmware upload tools probably **overwrite this information**. If that happens the information also needs to be rewritten to the device after firmware-upgrades. 

In future, the plan is to write those fields during production, so you won't have to deal with this, unless you are producing/ordering your own hardware from schematics/design and are flashing firmware for the first time. For now it has to be filled manually.

The relevant information is printed on the board (see Image 1) and consists of: 
- "variant" (the module name)
- "version_minor" (1st version number (X): vX.Y)
- "version_fix" (2nd version number (Y): vX.Y)
- and "batch" (default 0).

To write it to the board, use the included programming tool:
```
python3 tools/board_id_writer.py [VARIANT] [VERSION_MINOR] [VERSION_FIX] [BATCH] --port [SERIAL DEVICE PATH OR COM PORT]
```

<img src=docs/media/i2_3d_v1_info.png width="300">

*Image 2: Example for hardware information i2*

*e.g. for the i2 hardware v1.0 (batch 0)*
```
python3 tools/board_id_writer.py i2 1 0 0 --port /dev/ttyUSB0
```

## Contribution
For any contributions please refer to the central [contribution guide](https://gitlab.awi.de/osbk/community/-/blob/main/docs/guides/contribution-guide.md).\
For setting up the development environment see [development guide](./docs/guides/README.md#development).

# About 
The firmware is coded using VisualStudioCode with the Pymakr extension.

## Versioning
The interface firmware is using [Semantic Versioning 2.0.0](https://semver.org/spec/v2.0.0.html):
- MAJOR: version for new variants, incompatible to previous versions
- MINOR: backward compatible new functionalitiies
- PATCH: backward compatible bug fixes, documentation

For more information refer to [https://semver.org/](https://semver.org/).

## Directory overview
The project structure is based on the [prunixish directory standard](https://gitlab.com/OSEGermany/osh-dir-std/-/tree/main/mod/prunixish). The project specific standard folder names are documented in the [contribution guide](https://gitlab.awi.de/osbk/gitlab-profile/-/blob/main/docs/contribution-guide.md#directory-standard).

This repository uses the following structure:
- **[docs](/src)**: documentation & supplementary material
    - **[guides](/docs/guides)**: documentation content
    - **[media](/docs/media)**: images for documentation
- **[src](/src)**: source code
- **[tools](/tools)**: developer tools

# License and Liability

This Open Source Software project is licensed under the [BSD-3-Clause](https://opensource.org/license/bsd-3-clause)

This permissive license allows the to use, study, modify and redistribute the code without restrictions, as long as the copyright notice is retained. The source code is explicitly provided without any liability or warranty. The license allows the redistribution under different licenses, as long as the original copyright notice is retained.

The [license text](LICENSE.md) is provided in the repository. 
