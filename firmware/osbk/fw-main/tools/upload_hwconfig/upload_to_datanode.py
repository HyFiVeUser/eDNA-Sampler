import json
import pprint
import requests
import sys

def upload_hwconfig():
    # read the json configuration
    with open('config.json') as config_json_file:
        hw_config = json.load(config_json_file)
        config_json_file.close()
    
    # read the python code for the interface-mcu
    with open('sensor_lib.py') as interface_code_file:
        code = interface_code_file.read()
        code = code.replace("\n", "\\n").replace("\"", "\\\"")
        interface_code_file.close()

    print('\nThe following content was read:')
    print(f'hw_config: {hw_config}')
    print(f'code: {code}')

    # add the code to the json
    hw_config['interfaceMcu']['pythonCode'] = code

    print('\nThe merged json looks like this:')
    pprint.pprint(hw_config)

    # upload the configuration
    url = sys.argv[1] + '/hardware-config'
    header = {
        'Content-type': 'application/json',
        'Accept': 'application/json'
    }
    body = {
        'uuid': '3fa85f64-5717-4562-b3fc-2c963f66afa6',
        'name': 'test-config',
        'description': 'for testing',
        'config': json.dumps(hw_config)
    }
    response = requests.post(url, headers=header, json = body)
    print(f'\n{response.status_code}: {response.content}')


if __name__ == '__main__':
    upload_hwconfig()
