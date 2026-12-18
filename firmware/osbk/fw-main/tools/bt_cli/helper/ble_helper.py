from bleak import BleakScanner, BleakClient

import asyncio
import struct
from math import ceil


OSBK_BASE_UUID = "-83a3-449e-afeb-52e55909e63c"
CHARACTERISTIC_LENGTH = 512
TRANSPORT_HEADER_SIZE = 10
# Limit outbound packet size from this tool. Set to 180 to mimic old app behavior.
MAX_TRANSMIT_PACKET_SIZE = 512


async def scan_and_select():
    """Scan for BLE devices whose name starts with 'osbk-' and let the user pick one."""
    print("Scanning for Bluetooth Low Energy (BLE) devices...")
    devices = await BleakScanner.discover(1)

    # Filter devices whose name starts with "osbk-"
    filtered_devices = [device for device in devices if device.name and device.name.startswith("osbk-")]

    if not filtered_devices:
        print("No devices found with names starting with 'osbk-'.")
        return None

    print("Available devices:")
    for idx, device in enumerate(filtered_devices, start=1):
        print(f"{idx}: {device.name} ({device.address})")

    while True:
        try:
            choice = int(input("Enter the number of the device you want to select: "))
            if 1 <= choice <= len(filtered_devices):
                selected_device = filtered_devices[choice - 1]
                print(f"Selected device: {selected_device.name} ({selected_device.address})")
                return selected_device
            else:
                print(f"Invalid choice. Please enter a number between 1 and {len(filtered_devices)}.")
        except ValueError:
            print("Invalid input. Please enter a number.")


async def connect_to_device(address, disconnect_handler):
    """Connect to a BLE device given its address."""
    print(f"Connecting to device at {address}...")
    client = BleakClient(address, disconnect_handler)
    await client.connect()
    print(f"Connected. Negotiated MTU: {client.mtu_size}")
    return client


async def unsubscribe_all_characteristics(client: BleakClient, srv_uuid: str):
    """
    Unsubscribe from all characteristics on the connected device that support
    notify or indicate.
    
    :param client: A connected BleakClient instance.
    """
    services = client.services
    for service in services:
        if service.uuid.lower() == srv_uuid.lower():
            for char in service.characteristics:
                # If it supports either notify or indicate, assume we subscribed
                if "notify" in char.properties or "indicate" in char.properties:
                    # print(f"Unsubscribing from characteristic {char.uuid}")
                    await client.stop_notify(char.handle)
    print("Done unsubscribing from all notify/indicate characteristics.")

def compute_16bit_checksum(data: bytes) -> int:
    """
    Computes a 16-bit CRC (CRC-16-CCITT) over `data` 
    using polynomial 0x1021, initial value 0xFFFF, 
    no reflection, and no final XOR. 
    """
    crc = 0xFFFF
    for b in data:
        crc ^= (b << 8)
        for _ in range(8):
            if (crc & 0x8000) != 0:
                crc = ((crc << 1) ^ 0x1021) & 0xFFFF
            else:
                crc = (crc << 1) & 0xFFFF
    # return crc & 0xFFFF
    return 0xDEAD


def get_tx_packet_size_from_mtu(client: BleakClient) -> int:
    mtu = client.mtu_size if client.mtu_size else 23
    att_payload_max = max(1, mtu - 3)
    hard_cap = min(MAX_TRANSMIT_PACKET_SIZE, CHARACTERISTIC_LENGTH)
    tx_packet_size = min(att_payload_max, hard_cap)
    return max(TRANSPORT_HEADER_SIZE + 1, tx_packet_size)

async def send_chunked(client: BleakClient, chr: str, message: str) -> None:
    """
    Sends 'message' as multiple BLE writes, conforming to the Transfer_Packet_t format:
    
    struct Transfer_Packet_t {
        struct {
            uint16_t total_num_packets;
            uint16_t whole_packet_checksum;
        } metadata;
        struct {
            uint16_t index;
            uint16_t checksum;
            uint16_t payload_size;
            uint8_t  payload[BLE_ATT_ATTR_MAX_LEN - 5 * sizeof(uint16_t)];
        } chunk;
    } __packed;

    In this example, we assume the max characteristic size is 180 bytes. 
    Hence each packet is at most 180 bytes, with:
      -  2 bytes: total_num_packets
      -  2 bytes: whole_packet_checksum
      -  2 bytes: index
      -  2 bytes: chunk checksum
      -  2 bytes: payload_size
      = 10 bytes overhead
      => Up to 170 bytes of actual payload per packet.
    
    :param client: A connected BleakClient instance.
    :param characteristic_uuid: The UUID (string) of the characteristic to write to.
    :param message: The full string to transmit, split into multiple chunks.
    """
    # Convert message to bytes (UTF-8 here, adjust as needed).
    data_bytes = message.encode("utf-8")

    # Compute overall checksum of the entire message.
    whole_packet_checksum = compute_16bit_checksum(data_bytes)
    # print(f"Whole packet checksum={whole_packet_checksum}")

    tx_packet_size = get_tx_packet_size_from_mtu(client)
    max_payload_per_chunk = tx_packet_size - TRANSPORT_HEADER_SIZE
    print(
        f"Using TX packet size {tx_packet_size} bytes "
        f"(MTU={client.mtu_size}, payload={max_payload_per_chunk})."
    )

    # Compute how many total chunks we'll need.
    total_num_packets = ceil(len(data_bytes) / max_payload_per_chunk)

    # Send each chunk.
    for index in range(total_num_packets):
        # Slice out the portion for this chunk.
        start = index * max_payload_per_chunk
        end = min(start + max_payload_per_chunk, len(data_bytes))
        chunk_payload = data_bytes[start:end]

        # Compute chunk-level checksum. 
        # (Typically just sum of the chunk payload, but adjust as required.)
        chunk_checksum = compute_16bit_checksum(chunk_payload)
        # print(f"Chunk {index} checksum={chunk_checksum}")
        
        # Construct the packet as per Transfer_Packet_t:
        #
        # struct Transfer_Packet_t {
        #   // metadata
        #   uint16_t total_num_packets;
        #   uint16_t whole_packet_checksum;
        #
        #   // chunk
        #   uint16_t index;
        #   uint16_t checksum;   // chunk-level
        #   uint16_t payload_size;
        #   uint8_t payload[...];
        # }
        #
        # We'll pack the first 5 fields (2 bytes each = 10 bytes), then append the payload.
        #
        # Note that all fields are little-endian ("<") and 16-bit fields are "H" in Python struct format.

        packet = struct.pack(
            "<HHHHH",                 # 5 x 16-bit unsigned = 10 bytes
            total_num_packets,        # total_num_packets
            whole_packet_checksum,    # whole_packet_checksum
            index,                    # index
            chunk_checksum,           # chunk.checksum
            len(chunk_payload)        # chunk.payload_size
        ) + chunk_payload

        # Write only the valid bytes for this chunk:
        # 10-byte header + payload_size bytes.
        await client.write_gatt_char(chr, packet)

    print(f"All {total_num_packets} packets sent.")

async def request_chunked(client: BleakClient, characteristic_uuid: str, message: str) -> str:
    """
    1) Subscribes to notifications on `characteristic_uuid`.
    2) Sends 'message' in chunks to `characteristic_uuid`.
    3) Collects the chunked response from the device in the same Transfer_Packet_t format,
       reassembles it into a single byte array, and returns it decoded as UTF-8.
    """

    # We'll accumulate the response chunks here
    # until we've received all of them.
    rx_done = asyncio.Event()  # Signals we've got the entire response
    rx_num_packets = None
    rx_whole_checksum = None
    rx_chunks = {}  # index -> payload (bytes)
    rx_count = 0

    # Notification callback: parse chunked response
    def _notification_handler(sender: int, data: bytes):
        nonlocal rx_num_packets, rx_whole_checksum, rx_count

        # Parse the first 10 bytes = 5 x uint16_t
        if len(data) < 10:
            print(f"Ignoring short packet (size={len(data)}).")
            return

        total_packets, whole_ck, index, chunk_ck, payload_size = struct.unpack("<HHHHH", data[:10])
        if len(data) < 10 + payload_size:
            print(
                f"WARNING: Chunk {index} shorter than payload_size "
                f"(len={len(data)} payload_size={payload_size}). Ignoring."
            )
            return
        payload = data[10 : 10 + payload_size]

        # If we haven't initialized rx_num_packets yet, store them
        if rx_num_packets is None:
            rx_num_packets = total_packets
            rx_whole_checksum = whole_ck
            rx_count = 0
            rx_chunks.clear()

        # Check for mismatch (e.g. device sending different chunk set)
        if total_packets != rx_num_packets or whole_ck != rx_whole_checksum:
            print("WARNING: Received a chunk with mismatched metadata. Ignoring.")
            return

        # Check chunk checksum
        # print(f"Chunk {index} received checksum={chunk_ck} own checksum={compute_16bit_checksum(payload)}")
        if compute_16bit_checksum(payload) != chunk_ck:
            print(f"WARNING: Chunk {index} checksum mismatch. Ignoring.")
            return

        # Store chunk if not already stored
        if index not in rx_chunks:
            rx_chunks[index] = payload
            rx_count += 1

            print(f"Received chunk {index+1}/{rx_num_packets} (size={payload_size}).")

            # If we've got them all, signal rx_done
            if rx_count == rx_num_packets:
                rx_done.set()

    # 1) Start notifications
    await client.start_notify(characteristic_uuid, _notification_handler)

    try:
        # 2) Send your chunked request
        await send_chunked(client, characteristic_uuid, message)

        print("Request sent. Waiting for chunked response...")

        # 3) Wait for all chunks to arrive (or a timeout if you wish).
        #    If you expect multiple chunked responses in a row,
        #    you'd need a more advanced approach. We'll assume 1 set here.
        try:
            await asyncio.wait_for(rx_done.wait(), timeout=5.0)
        except asyncio.TimeoutError:
            print("Timed out")
            # Return empty string or raise an exception
            return ""


    finally:
        # Stop notifications once we're done (or if something went wrong).
        await client.stop_notify(characteristic_uuid)

    # Reassemble the payload data
    # Sort by index and concatenate
    full_response = bytearray()
    for idx in sorted(rx_chunks.keys()):
        full_response.extend(rx_chunks[idx])

    # Validate the combined data's checksum
    # print(f"Whole message received checksum={rx_whole_checksum} own checksum={compute_16bit_checksum(full_response)}")
    if compute_16bit_checksum(full_response) != rx_whole_checksum:
        print("WARNING: Checksum mismatch on full response.")
    else:
        print("Full response checksum matches.")

    # Return as a UTF-8 string (adjust decoding as necessary)
    print(f"Raw response: {full_response}")
    return full_response.decode("utf-8", errors="replace")


async def send_characteristic(client: BleakClient, chr: str, msg: str):
    await client.write_gatt_char(chr, msg.encode("utf-8"))


async def print_response(response: str):
    if not response:
        print("Response: <empty>")
        return
    if len(response) < 2:
        cmd = response[0].encode("utf-8")[0]
        print(f"Response: cmd=0x{cmd:02x} payload=<missing>")
        return
    cmd = response[0].encode("utf-8")[0]
    code = response[1].encode("utf-8")[0]
    if code <= 5:
        print(f"Response: cmd=0x{cmd:02x} resp=0x{code:02x}")
    else:
        print(f"Response: cmd=0x{cmd:02x} payload={response[1:]}")
