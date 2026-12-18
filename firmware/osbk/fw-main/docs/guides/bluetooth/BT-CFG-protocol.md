# Protocol Description
The service uses an ASCII protocol for interacting with the modules configuration.
Messages consist of a command byte followed by optional payload fields.

## Message Structure
Request:
```text
+-----------+----------------------------+
| Byte 0    | Command Type (char)        |
+-----------+----------------------------+
| Bytes 1-n | Payload (variable size)    |
+----------------------------------------+
```

## Command Types
| Cmd char | Command    | Description   | Payload Format                                            |
| -------- | ---------- | ------------- | --------------------------------------------------------- |
| 0        | LS         | List Files    | None required                                             |
| 1        | FG         | Get File      | filename (`max_filename_sz` bytes, zero padded)           |
| 2        | FS         | Save File     | filename (`max_filename_sz` bytes, zero padded) + content |
| 3        | C          | New Config    | JSON configuration string                                 |

### General Error Codes
* `0x01`: UNKNOWN_COMMAND (invalid command format)
* Example Responses:
  * `0x0a 0x01` in case of unknown command `0x0a`

## Command-Specific Responses

### List Files (LS)
Command: `'0x00'`\
Response Format:
* On success: prefixed command byte echo and UTF-8 JSON array string, no explicit terminator
* Example Response:
  * `0x00 + "["sensor_lib.py", 'additional_lib.py"]"`

### Get File (FG)
Command: `0x01`\
Response Format:
* On success: File contents (variable length)
* Error Codes:
  * `0x04`: FILE_NOT_FOUND (file not found)\
* Example Response: 
  * `0x01 0x04` in case of file not found in internal flash
  * `0x01 + "print("Hello World!")"`

### Save File (FS)
Command: `0x02`\
Response Format:
- Success: `0x00`
- Possible Error Codes:
  * `0x03`: on empty filename 
- Example Response:
  * `0x02 0x00`
  * `0x02 0x03`


### New Config (C)
Command: `0x03`
Response Format:
- On success: `0x00`
- Error Codes:
  * `0x02`: JSON_ERROR (invalid JSON format)
  * `0x03`: INVALID_CONFIG (invalid configuration content), for the time being not used, placeholder
-Example Response
  * `0x03 0x00` on success
  * `0x03 0x02` invalid json format
  * `0x03 0x03` in case of not valid configuration

## Response Structure
```text
+--------+------------------------+
| Byte 0 | Cmd Requested (char)   |
+--------+------------------------+
| Bytes  | Command-specific data  |
| 1-n    | (variable length)      |
+--------+------------------------+
```
- On responses the first byte is a repetition of the requested command and must be trimmed off to get the response. It can be checked to confirm it is the expected response.

## Implementation Notes
* Maximum filename size is 100 bytes (`max_filename_sz`) and it can be changed to whatever value is considered more logical
* Configuration should be valid JSON string
* FS saves to a path with the `imcu-code` directory as root, as requested from the client APP
* FG also uses paths with root in `imcu-code` except for getting config.json which is stored in root of LittleFS