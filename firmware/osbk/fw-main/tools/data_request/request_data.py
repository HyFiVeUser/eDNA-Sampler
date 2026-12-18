import json
import pprint
import serial
import sys
import time
import uuid

START = "2000-01-01T00:00:00Z"
END = "2000-05-01T10:40:00Z"
PORT = "COM5"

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
        msg = s.readline()
        if msg.decode("utf-8") != "\n":
            while msg[-2] == 126: # endline escaped with ~
                msg += s.readline()
            try:
                msg = msg.decode("utf-8")
                resp_uuid = msg.split("|")[1]
            except:
                continue
        
    print(f"Receiving:\n{msg}\n")
    s.close()
    # time.sleep(1)
    return msg

def request_data():
    msg_uuid = str(uuid.uuid4())
    message = append_checksum(f"MGC|{msg_uuid}|{START}/{END}|")
    bt_send(message)
    response = wait_for_response(msg_uuid)
    
    count = int(response.split("|")[2])

    # next_index = 0
    # num_of_measurements = 60
    # while next_index < count:
    #     if next_index + num_of_measurements - 1 >= count:
    #         num_of_measurements = count - next_index
    #     msg_uuid = str(uuid.uuid4())
    #     message = append_checksum(f"MGR|{msg_uuid}|{START}/{END}|{next_index}-{next_index + num_of_measurements - 1}|")
    #     bt_send(message)
    #     wait_for_response(msg_uuid)
    #     next_index += num_of_measurements


if __name__ == '__main__':
    request_data()