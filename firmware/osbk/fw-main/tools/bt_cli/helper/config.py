from helper.ble_helper import OSBK_BASE_UUID, request_chunked, print_response

from bleak import BleakClient
import  asyncio
import json
import os.path


CONFIG_UUID = "00010100"

async def send_files(client: BleakClient, filenames: list[str], path):
    for fname in filenames:
        f = open(path + fname)
        if(fname != "config.json"):
            startbyte = '\x02'
            msg = f"{startbyte}{fname.ljust(100, '\0')}" + f.read()
        else:
            startbyte = '\x03'
            msg = f"{startbyte}" + f.read()
        response = await request_chunked(client, CONFIG_UUID + OSBK_BASE_UUID, msg)
        await print_response(response)

async def config(client: BleakClient, params: list[str]):
    if len(params) <= 0:
        return False
    if not os.path.isfile(params[0]):
        return False

    f = open(params[0])
    config_json = json.load(f)
    f.close()

    if params[0].rfind('/') < 0:
        path = './'
        config_fname = params[0]
    else:
        path = params[0].rsplit('/', 1)
        config_fname = path[1]
        path = path[0]
        path += '/'

    fnames: list[str] = config_json['interfaceMcu']['pythonFileNames']
    fnames.append(config_fname)
    await send_files(client, fnames, path)

    return True

async def config_get(client: BleakClient, params: list[str]):
    for f in params:
        f = f.strip()
        if f == '':
            continue
        msg = f"\1{f}".ljust(101, '\0')
        content = await request_chunked(client, CONFIG_UUID + OSBK_BASE_UUID, msg)
        await print_response(content)

async def config_ls(client: BleakClient):
    msg = '\0'
    content = await request_chunked(client, CONFIG_UUID + OSBK_BASE_UUID, msg)
    await print_response(content)
