from helper.ble_helper import scan_and_select, connect_to_device
from helper.monitor import monitor
from helper.config import config, config_get, config_ls
from helper.send_time import send_time
from helper.storage import storage

import asyncio
from bleak import BleakClient


async def print_help(msg = "ble_cli.py"):
    print(msg)
    print("commands: exit, monitor, config, cls, cg, storage, time, help.")


async def process_command(client):
    cmd = input('> ').split(' ')
    if cmd[0] == "exit":
        return True

    elif cmd[0] == "monitor":
        await monitor(client)

    elif cmd[0] == "config":
        if not await config(client, cmd[1:]):
            await print_help("Couldn't open file.")

    elif cmd[0] == "cls":
        await config_ls(client)

    elif cmd[0] == "cg":
        await config_get(client, cmd[1:])

    elif cmd[0] == "storage":
        await storage(client, cmd[1:])

    elif cmd[0] == "time":
        await send_time(client)

    elif cmd[0] == "help":
        await print_help()

    else:
        await print_help(f'Unknown command "{cmd[0]}"')


async def main():
    disconnected_event = asyncio.Event()

    def handle_disconnect(_: BleakClient):
        """
        This function is called automatically by Bleak when the device disconnects.
        Instead of calling sys.exit(), we just set an asyncio event to notify main().
        """
        print("Device disconnected (callback)!")
        disconnected_event.set()

    selected_device = await scan_and_select()
    if not selected_device:
        return  # Nothing selected, just exit

    client = await connect_to_device(selected_device.address, handle_disconnect)

    try:
        exit = False
        while not exit:
            if disconnected_event.is_set():
                print("Disconnected event triggered. Exiting main loop.")
                break
            exit = await process_command(client)
    finally:
        await client.disconnect()
        print("Disconnected.")


if __name__ == "__main__":
    asyncio.run(main())
