#include "protocol.hpp"
#include <cmath>
#include <cstring>
using namespace std;

namespace agrirobot {

static void write_uint16(
    vector<uint8_t>& buffer,
    uint16_t value
) {
    buffer.push_back((value >> 8) & 0xFF);
    buffer.push_back(value & 0xFF);
}

static void write_uint32(
    vector<uint8_t>& buffer,
    uint32_t value
) {
    buffer.push_back((value >> 24) & 0xFF);
    buffer.push_back((value >> 16) & 0xFF);
    buffer.push_back((value >> 8) & 0xFF);
    buffer.push_back(value & 0xFF);
}

static void write_uint64(
    vector<uint8_t>& buffer,
    uint64_t value
) {
    for (int i = 7; i >= 0; --i) {
        buffer.push_back((value >> (i * 8)) & 0xFF);
    }
}

static uint16_t read_uint16(
    const vector<uint8_t>& buffer,
    size_t offset
) {
    return (static_cast<uint16_t>(buffer[offset]) << 8)
         | static_cast<uint16_t>(buffer[offset + 1]);
}

static uint32_t read_uint32(
    const vector<uint8_t>& buffer,
    size_t offset
) {
    return (static_cast<uint32_t>(buffer[offset]) << 24)
         | (static_cast<uint32_t>(buffer[offset + 1]) << 16)
         | (static_cast<uint32_t>(buffer[offset + 2]) << 8)
         | static_cast<uint32_t>(buffer[offset + 3]);
}

static uint64_t read_uint64(
    const vector<uint8_t>& buffer,
    size_t offset
) {
    uint64_t value = 0;

    for (int i = 0; i < 8; ++i) {
        value = (value << 8) | buffer[offset + i];
    }

    return value;
}

vector<uint8_t> encode_header(
    const ProtocolHeader& header
) {
    vector<uint8_t> buffer;

    write_uint16(buffer, header.magic);

    buffer.push_back(header.version);
    buffer.push_back(header.type);

    write_uint16(buffer, header.payload_length);
    write_uint32(buffer, header.sequence);
    write_uint64(buffer, header.timestamp);

    return buffer;
}

bool decode_header(
    const vector<uint8_t>& buffer,
    ProtocolHeader& header
) {
    if (buffer.size() < HEADER_SIZE) {
        return false;
    }

    // 檢查 Magic 是否正確
    if (read_uint16(buffer, 0) != MAGIC) {
        return false;
    }

    // 檢查 Protocol Version 是否支援
    if (buffer[2] != VERSION) {
        return false;
    }
    // 檢查 Packet Type 是否支援
    if (buffer[3] != TYPE_HEARTBEAT &&
        buffer[3] != TYPE_TRACTOR_STATE &&
        buffer[3] != TYPE_COMMAND) {
        return false;
    }

    // 檢查 Payload Length 是否超過限制
    if (read_uint16(buffer, 4) > MAX_PAYLOAD_SIZE) {
        return false;
    }

    size_t offset = 0;

    header.magic = read_uint16(buffer, offset);
    offset += 2;

    header.version = buffer[offset++];

    header.type = buffer[offset++];

    header.payload_length = read_uint16(buffer, offset);
    offset += 2;

    header.sequence = read_uint32(buffer, offset);
    offset += 4;

    header.timestamp = read_uint64(buffer, offset);

    return true;
}

vector<uint8_t> encode_heartbeat(
    const HeartbeatPayload& payload
) {
    vector<uint8_t> buffer;

    write_uint32(buffer, payload.device_id);

    return buffer;
}

vector<uint8_t> encode_tractor_state(
    const TractorStatePayload& payload
) {
    vector<uint8_t> buffer;

    uint32_t speed_bits;
    memcpy(&speed_bits, &payload.speed, sizeof(float));
    write_uint32(buffer, speed_bits);

    uint32_t heading_bits;
    memcpy(&heading_bits, &payload.heading, sizeof(float));
    write_uint32(buffer, heading_bits);

    write_uint32(buffer, payload.engine_rpm);

    return buffer;
}

vector<uint8_t> encode_command(
    const CommandPayload& payload
) {
    vector<uint8_t> buffer;

    buffer.push_back(payload.command);

    uint32_t speed_bits;
    memcpy(&speed_bits, &payload.target_speed, sizeof(float));
    write_uint32(buffer, speed_bits);

    return buffer;
}

vector<uint8_t> encode_packet(
    const ProtocolHeader& header,
    const vector<uint8_t>& payload
) {
    // 檢查 Payload 長度
    if (payload.size() > MAX_PAYLOAD_SIZE) {
        return {};
    }

    // 檢查 Header 宣告長度是否與實際 Payload 相同
    if (header.payload_length != payload.size()) {
        return {};
    }

    // 編碼 Header
    vector<uint8_t> buffer = encode_header(header);

    // 接上 Payload
    buffer.insert(
        buffer.end(),
        payload.begin(),
        payload.end()
    );

    return buffer;
}

bool decode_packet(
    const vector<uint8_t>& buffer,
    ProtocolHeader& header,
    vector<uint8_t>& payload
) {
    // 檢查 Header 是否完整
    if (buffer.size() < HEADER_SIZE) {
        return false;
    }

    // 取出 Header
    vector<uint8_t> header_buffer(
        buffer.begin(),
        buffer.begin() + HEADER_SIZE
    );

    // 解碼 Header
    if (!decode_header(header_buffer, header)) {
        return false;
    }

    // 檢查 Payload 長度
    if (buffer.size() != HEADER_SIZE + header.payload_length) {
        return false;
    }

    // 取出 Payload
    payload.assign(
        buffer.begin() + HEADER_SIZE,
        buffer.end()
    );

    return true;
}

SequenceResult check_sequence(
    SequenceTracker& tracker,
    uint32_t received_sequence
) {
    // 第一次收到封包
    if (!tracker.initialized) {
        tracker.initialized = true;
        tracker.last_sequence = received_sequence;
        return SequenceResult::First;
    }

    // 計算預期的下一個序號
    uint32_t expected_sequence =
        tracker.last_sequence + 1;

    // 序號正常
    if (received_sequence == expected_sequence) {
        tracker.last_sequence = received_sequence;
        return SequenceResult::InOrder;
    }

    // 重複封包
    if (received_sequence == tracker.last_sequence) {
        return SequenceResult::Duplicate;
    }

    // 使用無號整數的模數差值處理 uint32_t 循環
    uint32_t difference =
        received_sequence - tracker.last_sequence;

    // 收到較新的序號，但中間有封包遺失
    if (difference < 0x80000000u) {
        tracker.last_sequence = received_sequence;
        return SequenceResult::Missing;
    }

    // 收到較舊的序號，視為順序錯亂
    return SequenceResult::OutOfOrder;
}

bool decode_heartbeat(
    const vector<uint8_t>& buffer,
    HeartbeatPayload& payload
) {
    if (buffer.size() != 4) {
        return false;
    }

    payload.device_id = read_uint32(buffer, 0);

    return true;
}

bool decode_tractor_state(
    const vector<uint8_t>& buffer,
    TractorStatePayload& payload
) {
    if (buffer.size() != 12) {
        return false;
    }

    uint32_t speed_bits = read_uint32(buffer, 0);
    memcpy(&payload.speed, &speed_bits, sizeof(float));

    uint32_t heading_bits = read_uint32(buffer, 4);
    memcpy(&payload.heading, &heading_bits, sizeof(float));

    payload.engine_rpm = read_uint32(buffer, 8);

    // 檢查 Speed 是否為有限數值
    if (!isfinite(payload.speed)) {
        return false;
    }

    // 檢查 Heading 是否為有限數值
    if (!isfinite(payload.heading)) {
        return false;
    }

    // 檢查 Speed 範圍
    if (payload.speed < 0.0f ||
        payload.speed > 30.0f) {
        return false;
    }

    // 檢查 Heading 範圍
    if (payload.heading < 0.0f ||
        payload.heading >= 360.0f) {
        return false;
    }

    return true;
}

bool decode_command(
    const vector<uint8_t>& buffer,
    CommandPayload& payload
) {
    if (buffer.size() != 5) {
        return false;
    }

    payload.command = buffer[0];

    // 檢查 Command 是否為合法命令
    if (payload.command != COMMAND_START &&
        payload.command != COMMAND_STOP &&
        payload.command != COMMAND_SET_SPEED) {
        return false;
    }

    uint32_t speed_bits = read_uint32(buffer, 1);
    memcpy(&payload.target_speed, &speed_bits, sizeof(float));

    // 檢查 Target Speed 是否為有限數值
    if (!isfinite(payload.target_speed)) {
        return false;
    }

    // 檢查 Target Speed 範圍
    if (payload.target_speed < 0.0f ||
        payload.target_speed > 30.0f) {
        return false;
    }

    return true;
}

}
