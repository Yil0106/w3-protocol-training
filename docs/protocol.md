
# AgriRobot Protocol v0.1

## 1. Overview

AgriRobot Protocol v0.1 is a communication
protocol for agricultural robot systems.

It defines packet structure, message types,
data encoding and validation rules.

## 2. Packet Structure

Each packet consists of:

- Header
- Payload

## 3. Header Definition

| Field | Data Type | Size | Purpose |
|---|---|---|---|
| Magic | uint16 | 2 bytes | Identify packet |
| Version | uint8 | 1 byte | Protocol version |
| Type | uint8 | 1 byte | Message type |
| Payload Length | uint16 | 2 bytes | Payload size |
| Sequence | uint32 | 4 bytes | Packet sequence |
| Timestamp | uint64 | 8 bytes | Time information |

Total Header Size: 18 bytes.

## Payload

Payload contains the actual message data.

- Size: Variable (N bytes)
- Payload is not included in the Header.
- Total Packet Size = 18 + Payload Length.

## 4. Payload

Payload contains message-specific data.

Its structure depends on the message type.

## 5. Magic Field

Magic is used to identify AgriRobot packets.

- Data Type: uint16
- Size: 2 bytes
- Value: 0xA601
- Byte Order: Big-endian
 
The receiver must reject packets
with an incorrect Magic value.

## 6. Version Field

Version identifies the protocol version.

- Data Type: uint8
- Size: 1 byte
- Value: 1
- Meaning: AgriRobot Protocol v0.1

The receiver must reject packets
with unsupported versions.

## 7. Type Field

Type identifies the message type.

- Data Type: uint8
- Size: 1 byte

Message Type Definitions:

| Value | Name | Description |
|---|---|---|
| 1 | HEARTBEAT | Device heartbeat |
| 2 | TRACTOR_STATE | Tractor status data |
| 3 | COMMAND | Control command |

The receiver must reject unknown message types.

## 8. Payload Length Field

Payload Length specifies the size of the payload.

Maximum Payload Length: 1024 bytes

- Data Type: uint16
- Size: 2 bytes
- Unit: bytes
- Byte Order: Big-endian

The receiver uses Payload Length
to determine how many bytes to read.

The receiver must validate the payload length
before decoding the payload.

## 9. Sequence Field

Sequence identifies the packet order.

- Data Type: uint32
- Size: 4 bytes
- Unit: packet number
- Byte Order: Big-endian
- Initial Value: 1
- Increment: 1 for each transmitted packet

The sequence number wraps to 0
after reaching 4294967295.

Sequence is used for packet loss,
duplicate and out-of-order analysis.

## 10. Timestamp Field

Timestamp records the packet transmission time.

- Data Type: uint64
- Size: 8 bytes
- Unit: milliseconds
- Time Standard: Unix Epoch UTC
- Byte Order: Big-endian

Timestamp is used for packet timing
and latency analysis.

## 11. Heartbeat Payload

Heartbeat Payload contains device information.

| Field | Data Type | Size |
|---|---|---|
| Device ID | uint32 | 4 bytes |

Total Payload Size: 4 bytes.

Byte Order: Big-endian.

## 12. Tractor State Payload

Tractor State Payload contains tractor status information.

| Field | Data Type | Size |
|---|---|---|
| Speed | float | 4 bytes |
| Heading | float | 4 bytes |
| Engine RPM | uint32 | 4 bytes |

Total Payload Size: 12 bytes.

Speed Range: 0 to 30 m/s.
Heading Range: 0 to less than 360 degrees.

Floating-point format: IEEE 754 32-bit.

Byte Order: Big-endian.

## 13. Command Payload

Command Payload contains control instructions.

| Field | Data Type | Size |
|---|---|---|
| Command | uint8 | 1 byte |
| Target Speed | float | 4 bytes |

Total Payload Size: 5 bytes.

Command Definitions:

| Value | Name |
|---|---|
| 1 | START |
| 2 | STOP |
| 3 | SET_SPEED |

Target Speed Range: 0 to 30 m/s.

Floating-point format: IEEE 754 32-bit.

Byte Order: Big-endian.