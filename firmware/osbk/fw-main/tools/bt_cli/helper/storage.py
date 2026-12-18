from helper.ble_helper import OSBK_BASE_UUID, request_chunked, print_response

from bleak import BleakClient
import  asyncio
import json
import os.path
from datetime import time, timedelta
import isodate
from isodate.isoerror import ISO8601Error



STORAGE_UUID = "00020100"

MAX_DATARANGE_SIZE = 21

CMDS = {
    "MGC": 0,
    "MNC": 1,
    "MGR": 2,
    "MNR": 3
}


async def print_storage_help(msg: str = ""):
    if(msg != ""):
        print(msg)
        print("Command storage should have the following syntax:")
        print("  storage MGC|MNC")
        print("  storage MGR|MNR <datarange>")
        print("")
        print("<datarange>: <start index>-<end index>")


async def storage(client: BleakClient, params: list[str]):
    cmd = params[0]

    if cmd not in CMDS:
        await print_storage_help(f"Unknown subcommand {cmd}")
        return ""
    
    msg: str = chr(CMDS[cmd])

    if CMDS[cmd] == 2 or CMDS[cmd] == 3:
        if not params[1]:
            await print_storage_help(f"No datarange given for {cmd}")
            return ""
        
        datarange = params[1]
        if not all(p.isnumeric() for p in datarange.split('-', 1)) or len(datarange) > MAX_DATARANGE_SIZE:
            await print_storage_help(f"Invalid datarange {datarange}")
            return ""
        
        msg += datarange.ljust(MAX_DATARANGE_SIZE, '\0')
        
    print(f"sending request: {msg}")
    content = await request_chunked(client, STORAGE_UUID + OSBK_BASE_UUID, msg)
    await print_response(content)
