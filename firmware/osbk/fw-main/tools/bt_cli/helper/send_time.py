from helper.ble_helper import OSBK_BASE_UUID, send_characteristic

from bleak import BleakClient
import datetime


TIME_UUID = "00030100"

async def send_time(client: BleakClient):
    timestamp = datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%S.%fZ")
    print(f"sending timestamp: {timestamp}")
    await send_characteristic(client, TIME_UUID + OSBK_BASE_UUID, timestamp)
