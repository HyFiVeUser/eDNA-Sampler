<heading>

<H1>Development guide for OSBK firmware main</H1>

</heading>

This guide provides information for the compilation, development and debugging of the main firmware. 

**If you are setting up a new combination of main and interface boards, it is best to start with the installation process of the interface board.** Otherwise you might need to hold the *Reset Mcu* Button on the main board to prevent it from resetting the interface board, which can interrupt the installation process.

**Contents**

[toc]

# Manual installation
The firmware uses the PlatformIO-extension for Visual Studio Code and the Arduino-framework for the ESP32 series of processors.

This block provides information for the manual compilation and flashing of the firmware from source. Installation instructions for a quicker setup are included in the [basic firmware readme](/README.md). 

## Requirements
* Visual Studio Code: [https://code.visualstudio.com/download](https://code.visualstudio.com/download)
* PlatformIO extension: [https://marketplace.visualstudio.com/items?itemName=platformio.platformio-ide](https://marketplace.visualstudio.com/items?itemName=platformio.platformio-ide)
* Python best on 3.11 - 3.13 [https://www.python.org/downloads/](https://www.python.org/downloads/)

## Flashing the firmware

1) Install the PlatformIO-extension for Visual Studio Code (see above);

2) clone this (fw-main) repository and open it in Visual Studio Code;

3) open the repository as a PlatformIO-project;

4) connect the pcb via USB (main-mcu port);

5) build and flash the pcb by clicking the arrow in the bottom toolbar.
    - It might also be necessary to select the correct PlatformIO environment depending on the board you are trying to flash. By default this project builds for newer m-series boards that use a ESP32-S3 microcontroller. If you want to flash older boards that use the ESP32 microcontroller, select the `esp32release` environment by clicking on the environment button in the bottom toolbar next to the serial port selection.
    - On older Boards with ESP32 microcontrollers it might be neccessary to install [drivers](https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers?tab=downloads) for the CP2102 USB-to-UART chip on the board.

## Program the board_id fields
As all m-series boards are supported using a single firmware branch, the firmware needs to know about the specific board it runs on. This is done by writing board specific information into specific fields in the flash. The fields are stored in a separate partition and will usually not be overwritten by a firmware flash.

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

<img src=../media/m2_3d_v1_info.png width="300">

*Image 1: Example for hardware information m2*

*e.g. for the m2 hardware v1.1 (batch 1)*
```
python3 tools/board_id/board_id_writer.py m2 1 1 1 /dev/ttyUSB0
```

# Configuring an OSBK-Module
The simplest way of setting up an OSBK-Module is by using the App. For instructions see: [set-up guide](https://gitlab.awi.de/osbk/documentation/manuals/-/blob/main/docs/guides/set-up_guide.md?ref_type=heads)

For development purposes or to test out features the app doesn't support yet, there are other ways that might be helpful:

## Configuring via SD-Card
The module can use configurations from the SD-card. You can put the files in the root of the SD-cards filesystem. If there already is a `measurements` directory on the card, the filesystem should look like this:
```
measurements/
config.json
sensor_lib.py
optional_additional_files.py
```

A valid configuration consists of
- one mandatory `config.json`
- one mandatory `sensor_lib.py`
- any number of additional python files, `example.py`

On inserting the card or on boot the module consumes the configuration by overwriting the current active configuration and deleting the files on the SD-Card

## Other ways
There are some other more technical ways of configuring the module.
- You can use a python script that uses the modules bluetooth API, simulating how the OSBK App would upload a configuration (see [tools for development](#tools-for-development)).
- Or you can directly modify the internal flash filesystem to change the configuration (see [flashing a configuration directly](#flashing-a-configuration-directly-to-the-module)).

# Development

## Firmware structure

The following diagram shows the elements of the firmware:

<img src=../media/MainMCUTaskStruktur.drawio.svg width="800">  

_Image 1: Main MCU task structure_

The following documentation provides further information about the communication interfaces used in the main firmware:
- [Arduino as an ESP-IDF Component](arduino_as_an_espidf_component.md): Framework for ESP32 as ESP-IDF with Arduiono function support
- [SD-task](sd_storage.md): Storage of measurement-data on SD-card
- [Bluetooth protocoll](bt_protocol.md): API between bluetooth and mobile app to retrieve data
- [Serial Protocol](serial_protocol_between_mmcu_imcu.md): Communication API between main-MCU and interface-MCU

## Tools for Development
The [tools](/tools) directory contains python-scripts helping with development. You can use them after installing their respective requirements.txt.

- bt-cli: for manually sending and receiving messages to the module over bluetooth.
- data_request: for getting data from the module like the app.
- generate-measurements: create a folder with fake measurements like the module is saving them on the sd-card for testing different scenarios.
- upload_hwconfig: upload a module-configuration to the module.

## Platform io commands
In the PlatformIO tasks you can use
- General/Build: to (re)compile the program
- General/Upload: to compile and upload
- General/Monitor: to get a feedback with log on the main processor
    - terminal [v] should return the type name
- Platform/Erase flash: to fully emtpy the flash
- Clean: to delete all compiled data

## Flashing a configuration directly to the module:

Instead of using the python scripts you can also flash a filesystem image, containing a configuration, to the module.

- You need to recreate the file structure of the module in the data [directory](./data) of this project:

    ~~~
    ./data
        /imcu-code
            sensor_lib.py
            or_other_files.py
        config.json
    ~~~

- Then you can use the *Upload Filesystem Image* in the PlatformIO-Menu of the Activity Bar under *esp32s3release > Platform* (or *esp32release > Platform* for older hardware using a basic ESP32) to upload to the module.

## Development mode
The board can be set into development mode. This change is persistant over reboots and has to be disabled for using the module normally.
It activates the red LED on the board. However the LED could be active because of other reasons already. It is just meant to signal a state, which is not normal.

In development mode the board disables automatic resets of the IMCU when it becomes unresponsive. This is primarily useful when working on IMCU firmware or sensor code. (check out <https://gitlab.awi.de/osbk/firmware/fw-interface/-/blob/main/docs/guides/README.md?ref_type=heads#development>)

To activate development mode open a serial monitor on the MMCU and write `dev_mode on` followed by a line break.
To deactivate development mode write `dev_mode off` on the same serial monitor.

Both commands will get a response:
`Development mode changed to [ACTIVE/INACTIVE]`

## How to build documentation:

- Prerequisites:
    - [Python](https://wiki.python.org/moin/BeginnersGuide/Download)
    - [Doxygen](https://www.doxygen.nl/manual/install.html)

- You also need to install sphinx, the sphinx-rtd-theme and the breathe plugin for sphinx. For example by using the [requirements.txt](./docs/requirements.txt) file:

    ~~~bash
    cd docs
    ~~~

    ~~~bash
    pip install -r requirements.txt
    ~~~

- Then you can execute the [Makefile](./docs/Makefile) ([make.bat](./docs/make.bat) for Windows) selecting the output format. For example:

    ~~~bash
    make html
    ~~~

- A build directory will be created with the output.

# Debugging

## Seeing whats going on
There are a few ways to tell what is going on in the firmware while running.

### LEDs
The m-boards have three color LEDs to signal information about the state of the system. (For older hardware-versions [m1 until v1.1, m2 until v1.1, purple-module see *Older versions*).\
The different led-states are listed below:

Type      | Color | Info |
----------|-------|------|
Power-LED | green | Continuously on: Board has power and CPU started.<br>Off: Power not good.|
Status-LED| blue  | Blinking slow (1s on, 1s off): Firmware running normally.<br>Blinking fast (2 per second): No valid time, needs App or Network connection.<br>Otherwise: Firmware runs into errors.|
Error-LED | red   | Continuously on: Board has no connection to an interface board.|

#### Older versions
- m1 and m2 boards until hardware version v1.1 had no Error-LED. The Power-LED was red and was hardwired to the 3.3V rail.
- purple-module has the same red power-LED and blue status-LED. Additionally it has RGB-LEDs indicating more detailed states of the system.

### Serial-Output
The firmware outputs logging over the USB-serial connection. Before compilation you can choose a log-verbosity with the menuconfig-tool (Arduino Configuration > Debug Log Configuration > Default log level)

## Troubleshooting

### "Module not found" on compilation
If compilation or PlatformIO initialization fails with something like
```
ModuleNotFoundError: No module named 'idf_component_manager'
or similar:

```
Most likely a broken install of PlatformIO packages.
- If opened in an IDE (VS Code or CLion) close it.
- remove `.platformio` folder. Should be in home, like `~/.platformio`
- Reopen IDE or `pio run`

#### Python incompatibility (e.g. on Ubuntu 26.04)
If that doesn't help check the python version PlatformIO is using:\
- activate PIOs python environment:
``` bash
source ~/.platformio/penv/bin/activate
# or on Windows Powershell
~/.platformio/penv/Scripts/Activate.ps1
```
- check version:
``` bash
python --version
```

If it is using Python 3.14 or higher, these version are incompatible with the ESP-IDF version this project uses.

Workaround tested on Ubuntu 26.04 (anything from Python 3.11 to 3.13 should work):
- Install Python v3.13 if not already, e.g. by [building from source](https://docs.python.org/3/using/unix.html#building-python). But make sure to use `make altinstall` to keep the systems default python version.
- Manually install PlatformIO using Python v3.13:
    - Create venv for install:
    ``` bash
    python3.13 -m venv ~/.venvs/pio-install
    ```
    - Change into venv and install PlatformIO
    ``` bash
    source ~/.venvs/pio-install/bin/activate
    # from here on in the python 3.13 venv
    python -m pip install platformio
    rm -rf ~/.platformio
    ```
    - Now compilation should work in the terminal
    ``` bash
    # still in the venv
    cd /path/to/fw-main
    pio  run
    ```
- Configure Visual Studio Code to use the manual PlatformIO installation:
    - In the settings for the PlatformIO IDE extension:
        - disable "Use Builtin PIO Core"
        - set "Custom PATH"" to `/home/<user>/.venvs/pio-install/bin`
    - the settings.json should contain this:
    ``` json
    "platformio-ide.useBuiltinPIOCore": false,
    "platformio-ide.customPATH": "/home/YOUR_USER/.venvs/platformio-py311/bin"
    ```
- If PlatformIO tried to initialize itself before you could change the settings, it might be helpful to delete the `.platformio` folder again.



### No drivers supported

#### Check driver availability for older ESP32 based hardware variants (instead of ESP32-S3):
On Linux:
``` bash
modinfo usbserial # get info on this kernel module
```

or 

``` bash
modinfo cp210x # get info on this kernel module
```

On Windows:

install [drivers](https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers?tab=downloads) for the CP2102 USB-to-UART

### No writing permissions on Linux

 Add user to group dialout group (linux):
	sudo usermod -a -G dialout $USER
	
