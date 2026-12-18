# Protocol Description
The protocol defines a binary message structure for operations and request management between SD Card Handler Task and client Application with the help of Bluetooth Hanlder Task that is responsible for data reception. 

## Message Structure
```text
+--------+------------------------+
| Byte 0 | Command Type (uint8_t) |
+--------+------------------------+
| Bytes  | Payload (variable)     |
| 1...   |                        |
+--------+------------------------+
```

## Command Types
| Value | Command | Description            | Payload Format            |
| ----- | ------- | ---------------------- | ------------------------- |
| 0     | MGC     | Measurements get count | No payload (0 bytes)      |
| 1     | MNC     | Measurements new count | No payload (0 bytes)      |
| 2     | MGR     | Measurements get range | data_range (max 21 bytes) |
| 3     | MNR     | Measurements new range | data_range (max 21 bytes) |

### Payload formats
- data_range: `start-idx + '-' + end-idx` as string
  - where `start-idx` is the zero-based index of the first datapoint to be transmitted.
  - and `end-idx` is the zero-based index of the last datapoint to be included in the transmission.

### General Error Codes
* `0x01`: UNKNOWN_COMMAND (invalid command format)
* Example Responses:
  * `0x0a 0x01` in case of unknown command `0x0a`

## Command-Specific Formats

### Measurements Get Count (MGC)
The total number of measurements.\
Command: `0x00`\
Response Format:
- On success: Measurement count as string
- Error Codes:
  * `0x04`: device is busy (request queue full, or timeout for sd-task)
  * `0x05`: sd card unreachable
- Example Response
  * `0x00 + "105"`
  * `0x00 0x04`
  * `0x00 0x05`in case of sd-card not reachable


### Measurements New Count (MNC)
The number of measurements since the last successfull transmission.\
Command: `0x01`\
Response Format:
- On success: Measurement count as string
- Error Codes:
  * `0x04`: device is busy (request queue full, or timeout for sd-task)
  * `0x05`: sd card unreachable
- Example Response
  * `0x01 + "105"`  
  * `0x01 0x04`
  * `0x01 0x05`in case of sd-card not reachable


### Measurements Get Range (MGR)
Request measurements stored on the device by index range. Should be preceeded by MGC to get the number of measurements that can be requested.\
Command: `0x02`\
Response Format:
- On success: Measurements of requested chunk in the format `0x02 + idx-start(string) + '-' + idx-end(string) + '/' + number of datapoints requestable(string) + json-array of datapoints(string)'`
- Error Codes:
  * `0x02`: INVALID_DATARANGE (invalid data range format)
  * `0x03`: DATARANGE_TOO_BIG (too many data points requested)
  * `0x04`: device is busy (request queue full, or timeout for sd-task)
  * `0x05`: sd card unreachable
- Example Response
  * `0x02 0x02` in case of invalid datarange, if not have an dash to separate start and end indices
  * `0x02 0x03` in case of too big datarange (currently that's 60 datapoints for memory reasons)
  * `0x02 0x04` in case of a previously unhandled request
  * `0x02 0x05`in case of sd-card not reachable
  * `0x02 + "0-59/105[{"timestamp": "2026-02-05T15:48:05.000Z", "paramUuid": "01", "nvalue": 22.5}, {...}, ...}]"`

### Measurements New Range (MNR)
Request measurements stored on the device by index range. Similar to `MGR` but only includes the datapoints that are "new" since the last successfull transmission.
Therefore it should be preceeded by MNC to get the number of measurements that can be requested.\
For the firmware a "successfull transmission" is when the last chunk, according to the previous count response, is transmitted. This is a workaround until there is a command for the app
to explicitly mark measurements as "old".\
For example:
- The app requests the total count (MGC) which is 105
- The app requests the chunks 0-59, 60-104
- Even if more measurements are recorded by the device, the app stops at 105 (zero-based index 104).
- For the next transmission of "new" datapoints. Index 0 in a MNR request is the 106th total datapoint (zero based index 105).\

Command: `0x03`\
Response Format:
- On success: Measurements of requested chunk in the format `0x03 + idx-start(string) + '-' + idx-end(string) + '/' + number of datapoints requestable(string) + json-array of datapoints(string)'`
- Error Codes:
  * `0x02`: INVALID_DATARANGE (invalid data range format)
  * `0x03`: DATARANGE_TOO_BIG (too many data points requested)
  * `0x04`: device is busy (request queue full, or timeout for sd-task)
  * `0x05`: sd card unreachable
-Example Response
  * `0x03 0x02` in case of invalid datarange, if not have an dash to separate start and end indices
  * `0x03 0x03` in case of too big datarange (currently that's 60 datapoints for memory reasons)
  * `0x03 0x04` in case of a previously unhandled request
  * `0x03 0x05`in case of sd-card not reachable
  * `0x03 + "0-59/105[{"timestamp": "2026-02-05T15:48:05.000Z", "paramUuid": "01", "nvalue": 22.5}, {...}, ...}]"`

## Response Structure
```text
+--------+-----------------------------+
| Byte 0 | Command echo (uint8_t)      |
+--------+-----------------------------+
| Bytes  | Command-specific data       |
| 1-n    | (variable length)           |
+--------+-----------------------------+
```

## Implementation Notes
* Maximum data range size: 21 bytes (`max_datarange_sz`) and
* Data range must be in valid format(A dash between two numbers)
* data response includes the actual transmitted range, which may be smaller than requested if fewer datapoints exist. If no datapoints match, the json-array is empty and idx-start equals idx-end.
* the repsonse format is based on the old bluetooth Serial format, using slash '/' for separation. It can also be deleted and a binary protocol can be defined in more detail
* Error responses include error code only
