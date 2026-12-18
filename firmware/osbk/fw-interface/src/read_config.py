"""
Reads the config file for imcu in json format
JSON FILE
{
    "SENSOR_COUNT": 2,
    "SENSOR_INTERFACES": ["i2c", "uart"],
    "SENSOR_VOLTAGE": 3.3,
    "SENSOR_CURRENT": 1,
    "SENSOR_INTERVALS": [1000, 500]
}

"""

import ujson


def load_config(filename):
    """Load configuration data from a JSON file and return the values as variables."""
    # Open and read the JSON file
    try:
        with open(filename, 'r') as file:
            json_data = file.read()
        
        # Convert the JSON string to a Python dictionary
        config = ujson.loads(json_data)

        # Extract values from the dictionary
        sensor_count = config['interfaceMcu']['sensorCount']
        sensor_interfaces = config['interfaceMcu']['sensorInterfaces'] #SENSOR_INTERFACES = ["i2c", "uart"]
        sensor_voltage = config['interfaceMcu']['sensorVoltage']
        sensor_current = config['interfaceMcu']['sensorCurrent']
        sensor_interval = config['interfaceMcu']['sampleIntervalMs']
        
        return True, sensor_count, sensor_interfaces, sensor_voltage, sensor_current, sensor_interval
            
    except Exception as e:
        #print(f"Error open file: {e}")
        return False, f"Error open config file: {e}"
    

"""
// JSON-String
    const char* jsonString = R"({
        "mainMcu": {
            "datanodeAddress": "",
            "wifiSsid": "",
            "wifiPassword": "",
            "itemUuid": "",
            "itemToken": "",
            "paramUuid": "",
            "bluetoothName": "",
            "poweroffThresholdMs": 2000,
            "poweroffEnable": true,
            "measurementStart": -1,
            "measurementStop": -1
        },
        "interfaceMcu": {
            "sampleIntervalMs": 10000,
            "sensorPrepMs": 0,
            "pythonFileNames": ["sensor_lib.py"]
        }
    })";
"""
def load_config_fake(filename):
    """Load configuration data from a JSON file and return the values as variables."""
    # Open and read the JSON file
    try:
        with open(filename, 'r') as file:
            json_data = file.read()
        
        # Convert the JSON string to a Python dictionary
        config = ujson.loads(json_data)

        # Extract values from the dictionary
        sensor_count = 2
        sensor_interfaces = ["i2c", "uart"]
        sensor_voltage = 3.3
        sensor_current = 1
        sensor_intervals = [1000, 500]
        
        return True, sensor_count, sensor_interfaces, sensor_voltage, sensor_current, sensor_intervals
            
    except Exception as e:
        #print(f"Error open file: {e}")
        return False, f"Error open config file: {e}"
    