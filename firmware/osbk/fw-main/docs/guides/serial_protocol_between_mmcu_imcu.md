# Serial Protocol between Main-MCU and Interface-MCU
The protocol is based on ASCI and contains 3 important control characters that should be implemented configurable as they might change in future protocol versions. Every message send by Main-MCU is responsed by the Interface-MCU with the response character.
This protocol is partialy similar with PPP.


## control characters
This selection of control characters keeps a good readibility even when transferring program code.
Line breaks in the payload might be a little hard to read but this way payloads without line breaks don't go on to create extra long lines.

A good way to solve this issue enntirely would be the use of the ASCI control sequences speified for this use. Unfortunatly these are not commonly implemented in serial monitors and therefore might provide less readable output

- message seperator: "\n" (line break)
- field seperator: "|"
- escape character: "~"

### control character usage

A message starts and ends with the message seperator resulting in 2 seperators between messages.
This helps to clear any unusable data in the buffer from bootup. It can also help with readability as double line breaks ar unusual in the payload.

Fields are seperated with a single field seperator.

In case and control character is part of the payload it is preceeded with the escape character. This also applies to the escape character itself.


## fields
fields in braces are only applicable in certain commands
- command
- (filename)
- (timestamp)
- (sensor data id)
- payload
- checksum
Example: M_Time|1709901107|176\n

### commands Mmcu -> Imcu
all commands coming from the Mmcu are marked with a capital letter M
- update time
    - command: "M_Time"
    - payload: UnixTime (seconds since 1.1.1970 UTC)
- erase
    - command: "M_EraseFile"
    - payload: filename to erase
- new code
    - command: "M_SensorCode"
    - filename: name of the python code file
    - payload: sensor code in python. The data will be appended to the file in flash. A new file will be created if none exists.
- start measurement
    - command: "M_StartMeasurement"
    - payload: ""
- stop measurement
    - command: "M_StopMeasurement"
    - payload: ""
- restart Imcu
    - command: "M_ImcuRestart"
    - payload: ""

### commands Imcu -> Mmcu
- ready after (re)boot
    - command: "I_Ready"
    - payload: checksum from timestamp message
- Imcu acknowledged restart
    - command: "I_ImcuRestartAck"
    - payload: ""
- Imcu acknowledged receive of sensor code chunk to singal readiness for next chunk
    - command: "I_SensorCodeAck"
    - payload: ""
- new sensor data with timestamp
    - command: "I_DataTimestamp"
    - timestamp
    - sensor data id
    - payload: sensor data

### timestamp
The timestamp in UnixTime (seconds since 1.1.1970 UTC).

### sensor data id
Sensor data is numbered as sensors may provide multiple data points.
Sensors with a single data point still need to use id 0.

### payload
The payload can be any sequence of bytes as long as the command characters are escaped.

### checksum
For the checksum the entire message is used, excluding the starting and ending message seperators and excluding the checksum itself.

For now an additive 8-bit checksum is used.
All included bytes are added. The least significant byte is used as the checksum.

This might later be converted to a CRC checksum.

## examples
Send new time: Main-MCU -> Interface-MCU
```
\nM_Time|1709901107|54\n
```
Response: Interface-MCU -> Main-MCU
```
\nI_Ready|54|254\n
```
...

example for calculating the checksum with python:
```
sum = 0
for char in "T|1709901107|":
    sum += ord(char)
print(sum % 256)
```

## example procedure
### main procedure
0. **wake up**
1. **Mmcu -> Imcu**: new time
2. **Imcu -> Mmcu**: ready cmd
3. **Mmcu -> Imcu**: start measurement

### new config and sensor code procedure
4. **Mmcu -> Imcu**: stop measurement
5. **Mmcu -> Imcu**: erase config file
6. **Mmcu -> Imcu**: new config file
7. **Mmcu -> Imcu**: erase sensor file(s)
8. **Mmcu -> Imcu**: new sensor file(s)
9. **Mmcu -> Imcu**: reset for Imcu
10. **Imcu -> Mmcu**: reset acknowledged -> Imcu does restart
11. **Mmcu -> Imcu**: new time (Imcu needs time again after reboot)
12. **Imcu -> Mmcu**: ready cmd
13. **Mmcu -> Imcu**: start measurement
...
