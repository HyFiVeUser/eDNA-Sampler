# Arduino as an ESP-IDF Component
This describes the process of combining the Arduino libraries for the ESP32 in an ESP-IDF project with PlatformIO.

Espressif explains this [here](https://docs.espressif.com/projects/arduino-esp32/en/latest/esp-idf_component.html), but with PlatfomIO the setup it is a bit easier.

## Setup
PlatformIO has an example here: [espidf-arduino-blink](https://github.com/platformio/platform-espressif32/tree/master/examples/espidf-arduino-blink).

- Important is the `framework = arduino, espidf` line in the platformio.ini
- Then PlatformIO sets up the ESP-IDF project and generates a few CMake files. But in most cases they don't need to be changed.
- For a seamless transition from Arduino you can use a sdkconfig.defaults file defining the [settings](https://github.com/espressif/esp32-arduino-lib-builder/tree/master/configs) that are used with the Arduino framework. What worked for us (with SPIRAM): [sdkconfig.defaults](https://gitlab.awi.de/software-engineering/soop/hardware/purple-module/io.osbk.purple-module-fw-main/-/blob/esp-idf/sdkconfig.defaults?ref_type=heads)
- You can start the menuconfig tool with the PlatformIO Project Tasks to change the ESP-IDF settings. Interesting to better utilize the additional SPIRAM are:
    - Component config > ESP32-specific > Support for external, SPI-connected RAM
    - Component config > ESP32-specific > SPI RAM config > Try to allocate memories of WiFi and LWIP in SPIRAM firstly
    - Component config > Bluetooth > Bluedroid Options> BT/BLE will first malloc the memory from PSRAM
    - Component config > mbedTLS > Memory allocation strategy
    - Component config > ESP32-specific > SPI RAM config > Maximum malloc() size, in bytes, to always put in internal memory
- If you need different Flash partitioning than the default 4MB you can specify it in a .csv file and select it in the menuconfig tool under Partition Table > Custom partition CSV file
- Libraries can still be installed with PlatformIO
- And the firmware can use the Arduino framework as before

## More Info
Some helpful forum posts:
- https://community.platformio.org/t/arduino-as-espif-component-in-platformio-solution-that-works/36542
- https://community.platformio.org/t/framework-espidf-arduino/14949