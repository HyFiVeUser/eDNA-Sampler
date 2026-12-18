# Format for the sensor-configuration
These are the parameters a `config.json` file can have. Some entries are optional and some are always required.

For the `mainMcu`-part:
- empty strings are equivalent to the key missing and both are valid.
- the optional integers `measurementStop` and `measurementStart` are equivalent to -1 if missing, which results in the module always measuring.

For the `interfaceMcu`-part:
- almost everything is required, but arrays can be empty
- the `uuid` key can be omitted or empty if it's not already clear to which datanode-item the parameter should be synchronized to.

```
{
    "mainMcu": { required
        "datanodeAddress": string, optional,
        "wifiSsid": string, optional,
        "wifiPassword": string, optional,
        "itemUuid": string, optional,
        "itemToken": string, optional,
        "bluetoothName": string, optional,
        "poweroffThresholdMs": int, required,
        "poweroffEnable": bool, required,
        "measurementStart": int, optional,
        "measurementStop": int, optional
    },
    "interfaceMcu": { required
        "sensorInterfaces": array(string), required,
        "sensorBaudrate": int, required,
        "i2cFrequency": int, required,
        "sensorVoltage": float, required,
        "sampleIntervalMs": int, required,
        "sampleIntervalStart": string, required,
        "sensorPrepMs": int, required,
        "pythonFileNames": array(string), required,
        "parameters": [ array(parameter-object), required,
            {
                "id": string, required,
                "uuid": string, optional,
                "name": string, required,
                "unit": string, required,
                "icon": string, required,
                "type": string, required,
            }
        ]
    },
    "customFields": {
        can contain anything, optional
    }
}
```

A configuration could look like this:
```
{
    "mainMcu": {
            "datanodeAddress": "",
            "wifiSsid": "",
            "wifiPassword": "",
            "itemUuid": "",
            "itemToken": "",
            "bluetoothName": "",
            "poweroffThresholdMs": 2000,
            "poweroffEnable": false,
            "measurementStart": -1,
            "measurementStop": -1
    },
    "interfaceMcu": {
            "sensorInterfaces": [
                    "i2c"
            ],
            "sensorBaudrate": 19200,
            "i2cFrequency": 100000,
            "sensorVoltage": 3.3,
            "sampleIntervalMs": 1000,
            "sampleIntervalStart": "immediate"
            "sensorPrepMs": 0,
            "pythonFileNames": [
            "sensor_lib.py"
            ],
            "parameters": [
            {
                    "id": "01",
                    "uuid": "",
                    "name": "Temperature",
                    "unit": "degC",
                    "icon": "temperature-three-quarters"
            },
            {
                    "id": "02",
                    "uuid": "",
                    "name": "Humidity",
                    "unit": "%",
                    "icon": "droplet-percent"
            }
            ]
    },
    "customFields": {
        "example-key": "example",
    }
}
```

The configuration is split in three parts, one for the main-mcu that handles mainly communication and overall coordination of the module and one for the interface-mcu which handles everything sensor related. The third part `customFields` can be used testing out new configuration fields without breaking the model, but might be removed in the future.

Python files for the interface-mcu are only referenced in the configuration and sent separately as files.

### datanodeAddress, wifiSsid, wifiPassword, itemToken, paramUuid:

- The datanode address, WiFi SSID and password, itemtoken and the parameter-UUID int the parameters-array are needed if the module should establish a connection to a datanode and send datapoints to it on its own. If these values are left out or empty the module does not try to connect to the datanode.

### itemUuid:
- The itemUuid can be used by the app to verify if the module with its current configuration is already registered at the datanode in use. In the future this value might be needed by the module itself for communication with the datanode.

### bluetoothName:
- The bluetooth name is used alongside a fixed prefix of "osbk-" for the name the module advertises itself under.

### poweroffThresholdMs, poweroffEnable, measurementStart, measurementStop:
- The values poweroffThresholdMs, poweroffEnable, measurementStart and measurementStop are used to determine when to wake up to start measuring and if the module should power down in between measurements.

### sampleIntervalMs:
- The value for the sample interval controls how often (in milliseconds) the module sends its randomly generated sensor value via bluetooth (and if active via network).

### sensorInterfaces, sensorBaudRate, i2cFrequency, sensorVoltage
- These values are used to configure the sensor-interface.

### pythonFileNames:
- Under pythonFileNames you can list the names of python files the interface-mcu needs for reading the sensor.