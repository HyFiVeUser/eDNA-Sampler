# BT LE Interface
This describes the Bluetooth Low Energy interface used to communicate between the OSBK-app and -modules.

## GATT Interface for OSBK-Modules
The config, and data request characteristics use a chunked transport protocol to transmit longer messages than the 512 byte limit per characteristic-value. This is described in [BT-APP-binary-protocol.md](bluetooth/BT-APP-binary-protocol.md)
- Live Data Service: 00000000-83a3-449e-afeb-52e55909e63c
    - Parameter Count (Read): 00000100-83a3-449e-afeb-52e55909e63c\
      The number of parameters equal to the number of Parameter Reading characteristics.
    - Parameter Reading (Read, Indicate): 00000200-83a3-449e-afeb-52e55909e63c\
      Datapoints for all parameters are published on this characteristic. They can be distinguished by the `id` field of the json object. 

- Config Service: 00010000-83a3-449e-afeb-52e55909e63c\
    - Config Request (Read, Write, Indicate): 00010100-83a3-449e-afeb-52e55909e63c\
        List, read or save config and python files. Write for request and subscribe to indications for response.\
        Details see [BT-CFG-protocol.md](bluetooth/BT-CFG-protocol.md)
      
- Collected Data Service: 00020000-83a3-449e-afeb-52e55909e63c
    - Data Request (Read, Write, Indicate): 00020100-83a3-449e-afeb-52e55909e63c\
        Count and get the data. Write for request and subscribe to indications for response.\
        Details  see [BT-SD-protocol.md](bluetooth/BT-SD-protocol.md)

- Time Service: 00030000-83a3-449e-afeb-52e55909e63c
    - Time Set (Write): 00030100-83a3-449e-afeb-52e55909e63c\
      Write ISO timestamp to update the module.

- Calibration Service: 00040000-83a3-449e-afeb-52e55909e63c
    - Calibration Request (Read, Write, Indicate): 00040100-83a3-449e-afeb-52e55909e63c\
      Not yet implemented.

## General BT LE explanations
[Bluetooth Low Energy](https://learn.adafruit.com/introduction-to-bluetooth-low-energy/gatt) uses the GATT (Generic Attribute Profile) to exchange data. BT LE devices can be peripherals (e.g. the OSBK-module) or a central device (e.g. a smartphone or pc), where the peripheral acts as a server and the central device as a client.

A peripheral device advertises one or more 
- **profiles**, which can contain one or more 
    - **services**, which in return can contain one or more 
        - **characteristics**.

### Characteristics
A characteristic is like a variable or register and has a value in a given datatype. Each characteristic can have read or write access as well as some other attributes wether a central device can subscribe to it so that it gets notified if the value changes.\
Each characteristic has a UUID to identify it. The bluetooth standard defines some general characteristics that can be reused in different applications.

### Services
A service groups several characteristics into one logical unit similar to an object in json.\
Each service has, again, a UUID to tell the central device which characteristics it can contain. There are also some predefined services by the bluetooth standard.

### Profiles
Profiles are used to group several services together.

### Example
The **Environmental Sensing Profile** contains several services with different characteristics:
- **Environmental Sensing Service**:
    - **ESS Characteristic**(Read, Notify): e.g. for a temperature measurement
    - another **ESS Characteristic**(Read, Notify): e.g. for humidity readings
- **Device Information Service**:
    - **Manufacturer Name String**(Read)
    - **Model Number String**(Read)
    - **Serial Number String**(Read)
    - **Hardware Revision String**(Read)
    - **Firmware Revision String**(Read)
    - **Software Revision String**(Read)
    - **System ID**(Read)
    - ...
- **Battery Service**:
    - **Battery Level**(Read, Notify)
    - **Battery Health Status**(Read, Notify)
    - ...
