import json
import serial
import uuid
import os
import shutil

config_file = 'config.json'
example_file = 'config.json.example'

if not os.path.exists(config_file):
    # If config.json doesn't exist, copy from config.json.example
    shutil.copy(example_file, config_file)
    print(f"{config_file} not found. Created from {example_file}.")

PORT = "COM7"

s = serial.Serial(PORT)
s.close()

def append_checksum(msg: str):
    checksum = 0
    for char in msg:
        checksum += ord(char)
    return msg + str(checksum % 256)

def bt_send(msg: str):
    s.open()
    msg = "\n" + msg + "\n"
    print(f"Sending:{msg}")
    s.write(msg.encode("utf-8"))
    s.flush()

def wait_for_response(msg_uuid: str):
    resp_uuid = ""
    while msg_uuid != resp_uuid:
        s.readline()
        msg = s.readline()
        try:
            while msg[-2] == 126: # endline escaped with ~
                msg += s.readline()
        except:
            break
        msg = msg.decode("utf-8")
        resp_uuid = msg.split("|")[1]
    print(f"Receiving:\n{msg}\n")
    s.close()
    # time.sleep(1)

def send_hwconfig():
    # Now open the config.json (either newly created or existing one)
    with open(config_file) as config_json_file:
        hw_config = json.load(config_json_file)
        config_json_file.close()

    # and send all the files listed in the configuration
    for filename in hw_config['interfaceMcu']['pythonFileNames']:
        msg_uuid = str(uuid.uuid4())
        with open(filename) as python_file:
            payload = python_file.read().replace('~','~~').replace('\n','~\n').replace('|', '~|')
            message = append_checksum(f"F|{msg_uuid}|{filename}|{payload}|")
        bt_send(message)
        wait_for_response(msg_uuid)

        # msg_uuid = str(uuid.uuid4())
        # message = append_checksum(f"FG|{msg_uuid}|{filename}|")
        # bt_send(message)
        # wait_for_response(msg_uuid)
    
    # # list files
    # msg_uuid = str(uuid.uuid4())
    # message = append_checksum(f"LS|{msg_uuid}||")
    # bt_send(message)
    # wait_for_response(msg_uuid)

    # # read the configuration
    # msg_uuid = str(uuid.uuid4())
    # message = append_checksum(f"CG|{msg_uuid}||")
    # bt_send(message)
    # wait_for_response(msg_uuid)

    # send the configuration
    msg_uuid = str(uuid.uuid4())
    message = append_checksum(f"C|{msg_uuid}|{json.dumps(hw_config)}|")
    bt_send(message)
    wait_for_response(msg_uuid)

    # # read the configuration
    # msg_uuid = str(uuid.uuid4())
    # message = append_checksum(f"CG|{msg_uuid}||")
    # bt_send(message)
    # wait_for_response(msg_uuid)

    # # test unknown command
    # msg_uuid = str(uuid.uuid4())
    # message = append_checksum(f"T|{msg_uuid}||")
    # bt_send(message)
    # wait_for_response(msg_uuid)

    # # test file not found
    # msg_uuid = str(uuid.uuid4())
    # message = append_checksum(f"FG|{msg_uuid}|test.cpp|")
    # bt_send(message)
    # wait_for_response(msg_uuid)

    # # test json parse error
    # msg_uuid = str(uuid.uuid4())
    # message = append_checksum(f"C|{msg_uuid}|[wro:ng 'js'on,]]|")
    # bt_send(message)
    # wait_for_response(msg_uuid)

    # # test bt parse error
    # msg_uuid = str(uuid.uuid4())
    # message = append_checksum(f"C|{msg_uuid}|")
    # bt_send(message)
    # wait_for_response(msg_uuid)

    # # test keep-alive
    # msg_uuid = str(uuid.uuid4())
    # message = append_checksum(f"KA|{msg_uuid}||")
    # bt_send(message)
    # wait_for_response(msg_uuid)



if __name__ == '__main__':
    send_hwconfig()
