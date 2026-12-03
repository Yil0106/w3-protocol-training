#ifndef PROTOCOL_HPP
#define PROTOCOL_HPP
#include <cstddef>
#include <cstdint>
#include <vector>
using namespace std;

namespace agrirobot {

constexpr uint16_t MAGIC = 0xA601;
constexpr uint8_t VERSION = 1;

constexpr uint8_t TYPE_HEARTBEAT = 1;
constexpr uint8_t TYPE_TRACTOR_STATE = 2;
constexpr uint8_t TYPE_COMMAND = 3;

constexpr uint8_t COMMAND_START = 1;
constexpr uint8_t COMMAND_STOP = 2;
constexpr uint8_t COMMAND_SET_SPEED = 3;

constexpr uint16_t HEADER_SIZE = 18;
constexpr uint16_t MAX_PAYLOAD_SIZE = 1024;

struct ProtocolHeader {
    uint16_t magic;
    uint8_t version;
    uint8_t type;
    uint16_t payload_length;
    uint32_t sequence;
    uint64_t timestamp;
};

// Sequence Number 檢查結果
enum class SequenceResult {
    First,       // 第一個收到的封包
    InOrder,     // 序號正常
    Missing,     // 中間有封包遺失
    Duplicate,   // 重複封包
    OutOfOrder   // 封包順序錯亂
};

// Sequence Tracker
struct SequenceTracker {
    bool initialized = false;
    uint32_t last_sequence = 0;
};

struct HeartbeatPayload {
    uint32_t device_id;
};

struct TractorStatePayload {
    float speed;
    float heading;
    uint32_t engine_rpm;
};

struct CommandPayload {
    uint8_t command;
    float target_speed;
};

vector<uint8_t> encode_header(const ProtocolHeader& header);

bool decode_header(
    const vector<uint8_t>& buffer,
    ProtocolHeader& header
);

vector<uint8_t> encode_heartbeat(
    const HeartbeatPayload& payload
);

vector<uint8_t> encode_tractor_state(
    const TractorStatePayload& payload
);

vector<uint8_t> encode_command(
    const CommandPayload& payload
);

bool decode_heartbeat(
    const vector<uint8_t>& buffer,
    HeartbeatPayload& payload
);

bool decode_tractor_state(
    const vector<uint8_t>& buffer,
    TractorStatePayload& payload
);

bool decode_command(
    const vector<uint8_t>& buffer,
    CommandPayload& payload
);

bool decode_packet(
    const vector<uint8_t>& buffer,
    ProtocolHeader& header,
    vector<uint8_t>& payload
);

vector<uint8_t> encode_packet(
    const ProtocolHeader& header,
    const vector<uint8_t>& payload
);

SequenceResult check_sequence(
    SequenceTracker& tracker,
    uint32_t received_sequence
);

}

#endif