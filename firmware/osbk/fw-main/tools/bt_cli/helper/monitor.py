from .ble_helper import unsubscribe_all_characteristics, OSBK_BASE_UUID

from asyncio import sleep
from bleak import BleakClient
from bleak.backends.characteristic import BleakGATTCharacteristic
import keyboard
import json


def create_sensor_callback():
    """
    Returns a callback function that unpacks floats from the data
    and prints them side by side, labeled with the sensor_id.
    """
    def callback(_: BleakGATTCharacteristic, data: bytearray):
        # Unpack the data as an array of little-endian floats.
        # Adjust this if your data format is different.
        value = json.loads(data)

        # Print them side-by-side with the sensor ID
        # Example: Sensor "TempSensor": 23.45 24.01 25.87
        print(f"{value["id"]}: {value["nvalue"]}")

    return callback


async def subscribe_parameters(
    client: BleakClient,
    service_uuid: str,
    char_uuid: str,
    force_indicate: bool = False
):
    """
    Finds the specified service, reads the 'ID' descriptor from each characteristic,
    and subscribes to all that support notify/indicate. Prints data in callback.
    
    :param client: Connected BleakClient.
    :param service_uuid: The UUID of the service to search for (case-insensitive).
    :param force_indicate: If True, tries to use BLE indications instead of notifications 
                           (requires Bleak >= 0.20).
    """
    # Get all services
    services = client.services

    # Locate the target service
    target_service = None
    for svc in services:
        if svc.uuid.lower() == service_uuid.lower():
            target_service = svc
            break

    if not target_service:
        print(f"Service {service_uuid} not found.")
        return

    # For each characteristic in this service that supports notify/indicate,
    # read its descriptor-based ID, then subscribe with a callback.
    for char in target_service.characteristics:
        if char.uuid.lower() == char_uuid.lower():
            callback = create_sensor_callback()

            print(f"Subscribing to characteristic {char.uuid}")
            await client.start_notify(char.handle, callback, force_indicate=force_indicate)

    print("Done subscribing.")


async def monitor(client):
    SRV_UUID = "00000000" + OSBK_BASE_UUID
    CHR_UUID = "00000200" + OSBK_BASE_UUID
    await subscribe_parameters(client, SRV_UUID, CHR_UUID)

    exit = False

    def quit_callback():
        nonlocal exit
        exit = True
    keyboard.add_hotkey('q', quit_callback, suppress=True)
    while not exit:
        await sleep(0.001)
    keyboard.remove_hotkey('q')
    await unsubscribe_all_characteristics(client, SRV_UUID)
    
