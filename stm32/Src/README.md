# LoRaWAN Fport Usage via TTN


---

## Overview

TTN (The Things Network) enables communications in ranges longer than what WIFI would allow for with the help of LoRAWAN. Uplinks through TTN allow the end device to send data (sensor data, device information, etc) to TTN and from there it gets forwarded (via a TTN webhook) to a server over HTTP. Downlinks through TTN allow the user to send a message using the TTN API to an end device, allowing for remote operations. In both uplink and downlink messages, one of the key components of the message is the port, which is used to specify the contents of the payload. This document tracks the Fport mapping.

## Fport UPLINK Map
Device to Server
| Component                     | Fport | Payload Interpretation | Note |
|-------------------------------|-------|------------------------|------|
| MAC (Do Not Use)              |     0 |                        | Do Not Use |
| Legacy Sensor Interface       |     1 |                        |      |
| Sensor Uploads                |     2 |                        |      |
| Reserved                      |   200 |                        |      |
| Reserved                      |   201 |                        |      |
| Timesync request              |   202 |                        |      |
| Reserved                      |   203 |                        |      |

## Fport DOWNLINK Map
Server to Device
| Component                     | Fport | Payload Interpretation | Note |
|-------------------------------|-------|------------------------|------|
| MAC (Do Not Use)              |     0 |                        | Do Not Use |
| Debug Message                 |     1 | C string               | Payload is printed via APP_LOG to serial output. |
| Switch LoRaWAN Class          |     2 | 0x00=A, 0x01=B, 0x02=C | Must send exactly 1 byte payload. |
| Request Device Info           |     3 | Not Yet Implemented    | Intended to send an uplink (Fport not yet chosen) with device information such as Userconfig or LoRaWAN device class. |
| Solenoid / Relay Control      |     4 | See [stm32/lib/solenoid/include/solenoid.h](stm32/lib/solenoid/include/solenoid.h)  |  |
