
[![pipeline status](https://gitlab.awi.de/osbk/firmware/fw-main/badges/main/pipeline.svg)](https://gitlab.awi.de/osbk/firmware/fw-main/-/commits/main) 
[![Latest Release](https://gitlab.awi.de/osbk/firmware/fw-main/-/badges/release.svg)](https://gitlab.awi.de/osbk/firmware/fw-main/-/releases) 

# OSBK firmware main

The OSBK main firmware is the generic firmware required for all mainboards. This repository provides everything required for the reproduction of the main firmware. 

Within this README you will find the basic installation instructions. The repository provides further guides for building from source, development and troubleshooting, starting with the [firmware guide for developers](/docs/guides/README.md).

<img src=./docs/media/MainMCUTaskStruktur.drawio.svg width="400">  

*Image 1: Main MCU Task Structure, see firmware guide for details*

# Instructions

**If you are setting up a new combination of main and interface boards, it is best to start with the installation process of the interface board.** 

To install the mainboard firmware, the provided image needs to be flashed onto the board. We are providing precompiled firmware image bundles and a flash script to flash easily.

Additionally we need to tell the firmware which hardware it is running on. (see the "Programm the board_id fields" section below.)

## Requirements
* Python [https://www.python.org/downloads/](https://www.python.org/downloads/)

## Connect the mainboard
Connect the mainboard with a computer using the USB-c port (see Image 1). This ensures power supply and data connection for the mainboard.

<img src=./docs/media/m1_3d_v1.png width="300">

*Image 1: Example for power and data connection on the m1*

## Getting the image
The latest release can be found at the release page: [https://gitlab.awi.de/osbk/firmware/fw-main/-/releases](https://gitlab.awi.de/osbk/firmware/fw-main/-/releases). 

Download the "[...]full.zip" from the release files to get all partitions and the flash script (e.g. "*osbk-fw-main-esp32s3release-v0.3.1-full.zip*").

**Hint for older hardware:**

Hardware versions **m1 and m2 v1.2 or lower** use the ESP32 processor-modules. Newer hardware and any upcoming variants use the ESP32-S3 processor.

Starting with fw-main v0.3.0 the released images are built for the newer hardware variants using the ESP32-S3 processor. For m1 and m2 v1.2 or lower please follow the developer guide on [manual installation](docs/guides/README.md#manual-installation) and select the `esp32release` PlatformIO-environment.


## Uploading the images onto the mainboard
1) unpack the .zip file you just downloaded
2) open up a terminal and change into the unpacked zip folder
3) use python3 to execute the "flash_partition_manifest.py"
    - in case you need to specify the USB-Port or any other details, the script will tell you.

## Programm the board_id fields
As all m-series boards are supported using a single firmware branch, the firmware needs to know about the specific board it runs on. This is realised by writing board specific information into fields in the flash. The fields are stored in a separate partition and will usually not be overwritten by a firmware flash.

In future, the plan is to write those fields during production, so you won't have to deal with this, unless you are producing/ordering your own hardware from schematics/design and are flashing firmware for the first time. For now it has to be filled manually.

The relevant information is printed on the board (see Image 1) and consists of: 
- "variant" (the module name)
- "version_minor" (1st version number (X): vX.Y)
- "version_fix" (2nd version number (Y): vX.Y)
- and "batch" (default 0).

To write it to the board, use the included programming tool:
```
python3 tools/board_id/board_id_writer.py [VARIANT] [VERSION_MINOR] [VERSION_FIX] [BATCH] [SERIAL DEVICE PATH OR COM PORT]
```

<img src=./docs/media/m2_3d_v1_info.png width="300">

*Image 2: Example for hardware information m2*

*e.g. for the m2 hardware v1.1 (batch 1)*
```
python3 tools/board_id/board_id_writer.py m2 1 1 1 --port /dev/ttyUSB0
```

# Contribution
For any contributions please refer to our central [contribution guide](https://gitlab.awi.de/osbk/community/-/blob/main/docs/guides/contribution-guide.md).

# About 
The firmware is written using the PlatformIO development environment and the ESP-IDF framework with Arduino-ESP32 as a component.

## Versioning
The main firmware is using [Semantic Versioning 2.0.0](https://semver.org/spec/v2.0.0.html):
- MAJOR: version for new variants, incompatible to previous versions
- MINOR: backward compatible new functionalitiies
- PATCH: backward compatible bug fixes, documentation

For more information refer to [https://semver.org/](https://semver.org/).

## Directory overview
The project structure is based on the [prunixish directory standard](https://gitlab.com/OSEGermany/osh-dir-std/-/tree/main/mod/prunixish). The project specific standard folder names are documented in the [contribution guide](https://gitlab.awi.de/osbk/gitlab-profile/-/blob/main/docs/contribution-guide.md#directory-standard).

PlatformIO extension requires some individual folders. This repository thereby uses the following structure:
- **[docs](/docs)**: documentation content, including Sphinx files and sources for automated documentation
    - **[guides](/docs/guides)**: advanced development instructions
    - **[media](/docs/media)**: images for documentation
- **[src](/src)**: source code
- **[data](/data)**: required by PlatformIO for firmware flashed on the processor
- **[include](/include)**: required by PlatformIO for library information, used for version requests
- **[test](/test)**: PlatformIO unit testing
- **[tools](/tools)**: python scripts for development
- **[lib](/lib)**: included external content
- **[.vscode](/.vscode)** extension config for visualcode 

Additonally, following files are required in root:
- _.clang-format_: code formatting
- _CMakeLists.txt_: PlattformIO build tool
- _plattformio.ini_: project file with dependencies
- _sdkconfig.defaults_: PlattformIO build config
- _partitions.csv_: PlattformIO structure

# License and Liability

This Open Source Software project is licensed under the [BSD-3-Clause](https://opensource.org/license/bsd-3-clause)

This permissive license allows the to use, study, modify and redistribute the code without restrictions, as long as the copyright notice is retained. The source code is explicitly provided without any liability or warranty. The license allows the redistribution under different licenses, as long as the original copyright notice is retained.

The [license text](LICENSE.md) is provided in the repository. 
