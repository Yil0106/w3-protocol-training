# AgriRobot Communication Protocol

A custom communication protocol implementation developed using C++17.

This project focuses on protocol design, data serialization, packet validation, and sequence number tracking for an agricultural robot communication system.

## Features

- Custom packet header design
- Big-endian data serialization
- Heartbeat payload encoding and decoding
- Tractor state payload encoding and decoding
- Command payload encoding and decoding
- Complete packet encoding and decoding
- Payload length validation
- Invalid data detection
- NaN and Infinity validation
- Sequence number tracking
- Packet loss, duplicate, and out-of-order detection
- Sequence number wrap-around handling

## Protocol Specification

| Field | Data Type | Size |
|---|---|---|
| Magic | uint16 | 2 bytes |
| Version | uint8 | 1 byte |
| Type | uint8 | 1 byte |
| Payload Length | uint16 | 2 bytes |
| Sequence | uint32 | 4 bytes |
| Timestamp | uint64 | 8 bytes |

- Header Size: 18 bytes
- Maximum Payload Size: 1024 bytes
- Byte Order: Big-endian
- Protocol Version: 1

See [Protocol Specification](docs/protocol.md) for details.

## Payload Types

### 1. Heartbeat

Contains the device ID.

- Device ID: uint32
- Payload Size: 4 bytes

### 2. Tractor State

Contains tractor status information.

- Speed: float
- Heading: float
- Engine RPM: uint32
- Payload Size: 12 bytes

### 3. Command

Contains control instructions.

- Command: uint8
- Target Speed: float
- Payload Size: 5 bytes

Supported commands:

| Value | Command |
|---|---|
| 1 | START |
| 2 | STOP |
| 3 | SET_SPEED |

## Project Structure

```text
w3-protocol-training/
├── CMakeLists.txt
├── README.md
├── .gitignore
├── docs/
│   └── protocol.md
├── include/
│   └── protocol.hpp
└── src/
    ├── protocol.cpp
    └── test_protocol.cpp
```

## Requirements

- C++17
- CMake 3.16 or later
- GCC or another C++17-compatible compiler

## Build

Configure the project:

```bash
cmake -S . -B build
```

Build:

```bash
cmake --build build -j4
```

## Run Tests

```bash
./build/test_protocol
```

## Test Results

- Passed: 37
- Failed: 0

All enabled tests passed.

## Technologies

- C++
- C++17
- Linux
- CMake
- Git
- GitHub

## Author

AgriRobot Communication Protocol Training Project