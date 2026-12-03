#include <iostream>
#include <iomanip>
#include <vector>
#include "protocol.hpp"
using namespace std;

// ========================================
// 測試開關
// true  = 開啟
// false = 關閉
// ========================================

const bool ENABLE_SUCCESS_TRANSMISSION = true;
const bool ENABLE_FAILED_TRANSMISSION = true;

const bool ENABLE_SUCCESS_REJECTION = true;
const bool ENABLE_FAILED_REJECTION = true;

const bool ENABLE_SUCCESS_VERSION_REJECTION = true;
const bool ENABLE_FAILED_VERSION_REJECTION = true;

const bool ENABLE_TYPE_REJECTION = true;
const bool ENABLE_PAYLOAD_LENGTH_REJECTION = true;

// ========================================
// 測試結果統計
// ========================================

int passed_tests = 0;
int failed_tests = 0;

void show_result(const string& name, bool result)
{
    if (result) {
        cout << name << ": PASS\n";
        passed_tests++;
    }
    else {
        cout << name << ": FAIL\n";
        failed_tests++;
    }
}


int main()
{
    cout << "================================\n";
    cout << " AgriRobot Protocol Test\n";
    cout << "================================\n\n";


    // ========================================
    // 1. 建立原始 Header
    // ========================================

    agrirobot::ProtocolHeader original{};

    original.magic = agrirobot::MAGIC;
    original.version = agrirobot::VERSION;
    original.type = agrirobot::TYPE_TRACTOR_STATE;
    original.payload_length = 128;
    original.sequence = 42;
    original.timestamp = 1730000000123ULL;


    // ========================================
    // 2. Encoder
    // ========================================

    vector<uint8_t> encoded =
        agrirobot::encode_header(original);


    cout << "Hex Dump: ";

    for (uint8_t byte : encoded) {
        cout << hex
             << uppercase
             << setfill('0')
             << setw(2)
             << static_cast<int>(byte)
             << " ";
    }

    cout << dec << "\n\n";


    // ========================================
    // 3. Decoder
    // ========================================

    agrirobot::ProtocolHeader decoded{};

    bool decode_success =
        agrirobot::decode_header(encoded, decoded);


    bool same =
        original.magic == decoded.magic &&
        original.version == decoded.version &&
        original.type == decoded.type &&
        original.payload_length == decoded.payload_length &&
        original.sequence == decoded.sequence &&
        original.timestamp == decoded.timestamp;


    show_result(
        "Round-trip Test",
        decode_success && same
    );


    // ========================================
    // 4. 成功傳送
    // 完整 Header，長度為 18 bytes
    // ========================================

    if (ENABLE_SUCCESS_TRANSMISSION) {

        bool transmission_success =
            encoded.size() == agrirobot::HEADER_SIZE;

        show_result(
            "Success Transmission",
            transmission_success
        );
    }


    // ========================================
    // 5. 失敗傳送
    // 模擬資料不完整，只有 10 bytes
    // ========================================

    if (ENABLE_FAILED_TRANSMISSION) {

        vector<uint8_t> truncated(
            encoded.begin(),
            encoded.begin() + 10
        );

        bool transmission_success =
            truncated.size() == agrirobot::HEADER_SIZE;

        show_result(
            "Failed Transmission",
            !transmission_success
        );
    }


    // ========================================
    // 6. 成功拒絕
    // Decoder 必須拒絕不完整 Header
    // ========================================

    if (ENABLE_SUCCESS_REJECTION) {

        vector<uint8_t> truncated(
            encoded.begin(),
            encoded.begin() + 10
        );

        agrirobot::ProtocolHeader test_header{};

        bool result =
            agrirobot::decode_header(
                truncated,
                test_header
            );

        show_result(
            "Success Rejection",
            !result
        );
    }


    // ========================================
    // 7. 失敗拒絕
    // Magic 錯誤，Decoder 應該拒絕
    // ========================================

    if (ENABLE_FAILED_REJECTION) {

        vector<uint8_t> invalid = encoded;

        // 將 Magic 第一個 byte 改成 0x00
        invalid[0] = 0x00;

        agrirobot::ProtocolHeader test_header{};

        bool result =
            agrirobot::decode_header(
                invalid,
                test_header
            );

        // 如果 Decoder 接受錯誤 Magic，
        // 就代表拒絕測試失敗。
        show_result(
            "Failed Rejection",
            !result
        );
    }

    // ========================================
    // 8. Version 拒絕測試
    // ========================================

    // 成功拒絕：不支援的 Version 應被拒絕
    if (ENABLE_SUCCESS_VERSION_REJECTION) {

        vector<uint8_t> invalid_version = encoded;

        invalid_version[2] = 0x02;

        agrirobot::ProtocolHeader test_header{};

        bool result =
            agrirobot::decode_header(
                invalid_version,
                test_header
            );

        show_result(
            "Success Version Rejection",
            !result
        );
    }

    // 失敗拒絕：測試程式確認錯誤版本被接受時應判定失敗
    if (ENABLE_FAILED_VERSION_REJECTION) {

        vector<uint8_t> invalid_version = encoded;

        invalid_version[2] = 0x02;

        agrirobot::ProtocolHeader test_header{};

        bool result =
            agrirobot::decode_header(
                invalid_version,
                test_header
            );

        show_result(
            "Failed Version Rejection",
            !result
        );
    }

    // ========================================
    // Type Rejection Test
    // ========================================

    if (ENABLE_TYPE_REJECTION) {

        vector<uint8_t> invalid_type = encoded;

        // 將 Type 改成不支援的 99
        invalid_type[3] = 99;

        agrirobot::ProtocolHeader test_header{};

        bool result =
            agrirobot::decode_header(
                invalid_type,
                test_header
            );

        show_result(
            "Type Rejection Test",
            !result
        );
    }

    if (ENABLE_PAYLOAD_LENGTH_REJECTION) {
        vector<uint8_t> invalid_payload_length = encoded;

        // 1025 = 0x0401（Big-endian）
        invalid_payload_length[4] = 0x04;
        invalid_payload_length[5] = 0x01;

        agrirobot::ProtocolHeader test_header;

        bool result = agrirobot::decode_header(
            invalid_payload_length,
            test_header
        );

        show_result("Payload Length Rejection Test", !result);
    }

    // Heartbeat Encoder Test
    agrirobot::HeartbeatPayload heartbeat;
    heartbeat.device_id = 1;

    vector<uint8_t> heartbeat_bytes =
        agrirobot::encode_heartbeat(heartbeat);

    bool heartbeat_ok =
        heartbeat_bytes == vector<uint8_t>{0x00, 0x00, 0x00, 0x01};

    show_result("Heartbeat Encoder Test", heartbeat_ok);

    // Heartbeat Round-trip Test
    agrirobot::HeartbeatPayload decoded_heartbeat;

    bool heartbeat_decode_ok =
        agrirobot::decode_heartbeat(
            heartbeat_bytes,
            decoded_heartbeat
        );

    bool heartbeat_round_trip_ok =
        heartbeat_decode_ok &&
        decoded_heartbeat.device_id == heartbeat.device_id;

    show_result("Heartbeat Round-trip Test", heartbeat_round_trip_ok);

    // Heartbeat Invalid Length Test
    vector<uint8_t> invalid_heartbeat = {
        0x00, 0x00, 0x01
    };

    agrirobot::HeartbeatPayload invalid_heartbeat_data;

    bool invalid_heartbeat_result =
        agrirobot::decode_heartbeat(
            invalid_heartbeat,
            invalid_heartbeat_data
        );

    show_result(
        "Heartbeat Invalid Length Test",
        !invalid_heartbeat_result
    );

    // Tractor State Invalid Length Test
    vector<uint8_t> invalid_tractor = {
        0x41, 0x48, 0x00, 0x00,
        0x43, 0x34, 0x00, 0x00
    };

    agrirobot::TractorStatePayload invalid_tractor_data;

    bool invalid_tractor_result =
        agrirobot::decode_tractor_state(
            invalid_tractor,
            invalid_tractor_data
        );

    show_result(
        "Tractor State Invalid Length Test",
        !invalid_tractor_result
    );

    cout << "Heartbeat Payload Hex: ";

    for (uint8_t byte : heartbeat_bytes) {
        cout << hex << uppercase
            << setw(2) << setfill('0')
            << static_cast<int>(byte) << " ";
    }

    cout << dec << endl;

    // Tractor State Encoder Test
    agrirobot::TractorStatePayload tractor;

    tractor.speed = 12.5f;
    tractor.heading = 180.0f;
    tractor.engine_rpm = 2500;

    vector<uint8_t> tractor_bytes =
        agrirobot::encode_tractor_state(tractor);

    bool tractor_ok =
        tractor_bytes.size() == 12 &&
        tractor_bytes[8] == 0x00 &&
        tractor_bytes[9] == 0x00 &&
        tractor_bytes[10] == 0x09 &&
        tractor_bytes[11] == 0xC4;

    show_result("Tractor State Encoder Test", tractor_ok);

    // Tractor State Round-trip Test
    agrirobot::TractorStatePayload decoded_tractor;

    bool tractor_decode_ok =
        agrirobot::decode_tractor_state(
            tractor_bytes,
            decoded_tractor
        );

    bool tractor_round_trip_ok =
        tractor_decode_ok &&
        decoded_tractor.speed == tractor.speed &&
        decoded_tractor.heading == tractor.heading &&
        decoded_tractor.engine_rpm == tractor.engine_rpm;

    show_result("Tractor State Round-trip Test", tractor_round_trip_ok);

    cout << "Tractor State Payload Hex: ";

    for (uint8_t byte : tractor_bytes) {
        cout << hex << uppercase
            << setw(2) << setfill('0')
            << static_cast<int>(byte) << " ";
    }

    cout << dec << endl;

    // Command Encoder Test
    agrirobot::CommandPayload command;

    command.command = 1;
    command.target_speed = 12.5f;

    vector<uint8_t> command_bytes =
        agrirobot::encode_command(command);

    bool command_ok =
        command_bytes.size() == 5 &&
        command_bytes[0] == 0x01 &&
        command_bytes[1] == 0x41 &&
        command_bytes[2] == 0x48 &&
        command_bytes[3] == 0x00 &&
        command_bytes[4] == 0x00;

    show_result("Command Encoder Test", command_ok);

    // Command Round-trip Test
    agrirobot::CommandPayload decoded_command;

    bool command_decode_ok =
        agrirobot::decode_command(
            command_bytes,
            decoded_command
        );

    bool command_round_trip_ok =
        command_decode_ok &&
        decoded_command.command == command.command &&
        decoded_command.target_speed == command.target_speed;

    show_result("Command Round-trip Test", command_round_trip_ok);

    cout << "Command Payload Hex: ";

    for (uint8_t byte : command_bytes) {
        cout << hex << uppercase
            << setw(2) << setfill('0')
            << static_cast<int>(byte) << " ";
    }

    cout << dec << endl;

    // Complete Packet Encoder Test
    agrirobot::ProtocolHeader packet_header;

    packet_header.magic = agrirobot::MAGIC;
    packet_header.version = agrirobot::VERSION;
    packet_header.type = agrirobot::TYPE_COMMAND;
    packet_header.payload_length = command_bytes.size();
    packet_header.sequence = 100;
    packet_header.timestamp = 1730000000123ULL;

    vector<uint8_t> packet_bytes =
        agrirobot::encode_packet(packet_header, command_bytes);

    // Header 18 bytes + Command Payload 5 bytes = 23 bytes
    bool packet_ok =
        packet_bytes.size() == 23;

    show_result("Complete Packet Encoder Test", packet_ok);

    // Complete Packet Decoder Test
    agrirobot::ProtocolHeader decoded_packet_header;
    vector<uint8_t> decoded_packet_payload;

    bool packet_decode_ok =
        agrirobot::decode_packet(
            packet_bytes,
            decoded_packet_header,
            decoded_packet_payload
        );

    bool packet_round_trip_ok =
        packet_decode_ok &&
        decoded_packet_header.magic == packet_header.magic &&
        decoded_packet_header.version == packet_header.version &&
        decoded_packet_header.type == packet_header.type &&
        decoded_packet_header.payload_length == packet_header.payload_length &&
        decoded_packet_header.sequence == packet_header.sequence &&
        decoded_packet_header.timestamp == packet_header.timestamp &&
        decoded_packet_payload == command_bytes;

    show_result(
        "Complete Packet Decoder Test",
        packet_round_trip_ok
    );

    // Truncated Packet Test
    vector<uint8_t> truncated_packet(
        packet_bytes.begin(),
        packet_bytes.end() - 1
    );

    agrirobot::ProtocolHeader truncated_header;
    vector<uint8_t> truncated_payload;

    bool truncated_result =
        agrirobot::decode_packet(
            truncated_packet,
            truncated_header,
            truncated_payload
        );

    show_result(
        "Truncated Packet Test",
        !truncated_result
    );

    // Oversize Packet Test
    vector<uint8_t> oversized_payload(
        agrirobot::MAX_PAYLOAD_SIZE + 1,
        0xAA
    );

    agrirobot::ProtocolHeader oversized_header;

    oversized_header.magic = agrirobot::MAGIC;
    oversized_header.version = agrirobot::VERSION;
    oversized_header.type = agrirobot::TYPE_COMMAND;
    oversized_header.payload_length = oversized_payload.size();
    oversized_header.sequence = 101;
    oversized_header.timestamp = 1730000000123ULL;

    vector<uint8_t> oversized_packet =
        agrirobot::encode_packet(
            oversized_header,
            oversized_payload
        );

    bool oversized_ok = oversized_packet.empty();

    show_result("Oversize Packet Test", oversized_ok);

    // Payload Length Mismatch Test
    vector<uint8_t> mismatch_payload = {
        0x01, 0x41, 0x48, 0x00, 0x00
    };

    agrirobot::ProtocolHeader mismatch_header;

    mismatch_header.magic = agrirobot::MAGIC;
    mismatch_header.version = agrirobot::VERSION;
    mismatch_header.type = agrirobot::TYPE_COMMAND;

    // 故意宣告 4 bytes，但實際 Payload 是 5 bytes
    mismatch_header.payload_length = 4;
    mismatch_header.sequence = 102;
    mismatch_header.timestamp = 1730000000123ULL;

    vector<uint8_t> mismatch_packet =
        agrirobot::encode_packet(
            mismatch_header,
            mismatch_payload
        );

    bool mismatch_ok = mismatch_packet.empty();

    show_result("Payload Length Mismatch Test", mismatch_ok);

    // Command Invalid Length Test
    vector<uint8_t> invalid_command = {
        0x01, 0x41, 0x48, 0x00
    };

    agrirobot::CommandPayload invalid_command_data;

    bool invalid_command_result =
        agrirobot::decode_command(
            invalid_command,
            invalid_command_data
        );

    show_result(
        "Command Invalid Length Test",
        !invalid_command_result
    );

    // Invalid Command Test
    vector<uint8_t> invalid_command_code = {
        0x99, 0x41, 0x48, 0x00, 0x00
    };

    agrirobot::CommandPayload invalid_command_code_data;

    bool invalid_command_code_result =
        agrirobot::decode_command(
            invalid_command_code,
            invalid_command_data
        );

    show_result(
        "Invalid Command Test",
        !invalid_command_code_result
    );

    // Invalid Speed Test
    vector<uint8_t> invalid_speed = {
        0x03, 0xC1, 0xA0, 0x00, 0x00
    };

    agrirobot::CommandPayload invalid_speed_data;

    bool invalid_speed_result =
        agrirobot::decode_command(
            invalid_speed,
            invalid_speed_data
        );

    show_result(
        "Invalid Speed Test",
        !invalid_speed_result
    );

    // Overspeed Test
    vector<uint8_t> overspeed_data = {
        0x03, 0x41, 0xF1, 0x00, 0x00
    };

    agrirobot::CommandPayload overspeed_command;

    bool overspeed_result =
        agrirobot::decode_command(
            overspeed_data,
            overspeed_command
        );

    show_result(
        "Overspeed Test",
        !overspeed_result
    );

    // NaN Speed Test
    vector<uint8_t> nan_speed_data = {
        0x03, 0x7F, 0xC0, 0x00, 0x00
    };

    agrirobot::CommandPayload nan_command;

    bool nan_speed_result =
        agrirobot::decode_command(
            nan_speed_data,
            nan_command
        );

    show_result(
        "NaN Speed Test",
        !nan_speed_result
    );

    // Invalid Tractor Speed Test
    vector<uint8_t> invalid_tractor_speed = {
        0xC1, 0xA0, 0x00, 0x00,  // -20.0
        0x43, 0x34, 0x00, 0x00,  // 180.0
        0x00, 0x00, 0x09, 0xC4  // 2500 RPM
    };

    agrirobot::TractorStatePayload invalid_tractor_speed_data;

    bool invalid_tractor_speed_result = 
        agrirobot::decode_tractor_state(
            invalid_tractor_speed,
            invalid_tractor_speed_data
        );

    show_result(
        "Invalid Tractor Speed Test",
        !invalid_tractor_speed_result
    );

    // Tractor NaN Speed Test
    vector<uint8_t> tractor_nan_speed = {
        0x7F, 0xC0, 0x00, 0x00,  // NaN
        0x43, 0x34, 0x00, 0x00,  // 180.0
        0x00, 0x00, 0x09, 0xC4   // 2500 RPM
    };

    agrirobot::TractorStatePayload tractor_nan_data;

    bool tractor_nan_result =
        agrirobot::decode_tractor_state(
            tractor_nan_speed,
            tractor_nan_data
        );

    show_result(
        "Tractor NaN Speed Test",
        !tractor_nan_result
    );

    // Tractor Infinity Speed Test
    vector<uint8_t> tractor_infinity_speed = {
        0x7F, 0x80, 0x00, 0x00,  // +Infinity
        0x43, 0x34, 0x00, 0x00,  // 180.0
        0x00, 0x00, 0x09, 0xC4   // 2500 RPM
    };

    agrirobot::TractorStatePayload tractor_infinity_data;

    bool tractor_infinity_result =
        agrirobot::decode_tractor_state(
            tractor_infinity_speed,
            tractor_infinity_data
        );

    show_result(
        "Tractor Infinity Speed Test",
        !tractor_infinity_result
    );

    // Invalid Heading Test
    vector<uint8_t> invalid_heading = {
        0x41, 0x48, 0x00, 0x00,  // Speed: 12.5
        0xC1, 0xA0, 0x00, 0x00,  // Heading: -20.0
        0x00, 0x00, 0x09, 0xC4   // Engine RPM: 2500
    };

    agrirobot::TractorStatePayload invalid_heading_data;

    bool invalid_heading_result =
        agrirobot::decode_tractor_state(
            invalid_heading,
            invalid_heading_data
        );

    show_result(
        "Invalid Heading Test",
        !invalid_heading_result
    );

    // Oversized Heading Test
    vector<uint8_t> oversized_heading = {
        0x41, 0x48, 0x00, 0x00,  // Speed: 12.5
        0x43, 0xB4, 0x00, 0x00,  // Heading: 360.0
        0x00, 0x00, 0x09, 0xC4   // Engine RPM: 2500
    };

    agrirobot::TractorStatePayload oversized_heading_data;

    bool oversized_heading_result =
        agrirobot::decode_tractor_state(
            oversized_heading,
            oversized_heading_data
        );

    show_result(
        "Oversized Heading Test",
        !oversized_heading_result
    );
    

    // Heading NaN Test
    vector<uint8_t> heading_nan = {
        0x41, 0x48, 0x00, 0x00,  // Speed: 12.5
        0x7F, 0xC0, 0x00, 0x00,  // Heading: NaN
        0x00, 0x00, 0x09, 0xC4   // Engine RPM: 2500
    };

    agrirobot::TractorStatePayload heading_nan_data;

    bool heading_nan_result =
        agrirobot::decode_tractor_state(
            heading_nan,
            heading_nan_data
        );

    show_result(
        "Heading NaN Test",
        !heading_nan_result
    );

    // Heading Infinity Test
    vector<uint8_t> heading_infinity = {
        0x41, 0x48, 0x00, 0x00,  // Speed: 12.5
        0x7F, 0x80, 0x00, 0x00,  // Heading: +Infinity
        0x00, 0x00, 0x09, 0xC4   // Engine RPM: 2500
    };

    agrirobot::TractorStatePayload heading_infinity_data;

    bool heading_infinity_result =
        agrirobot::decode_tractor_state(
            heading_infinity,
            heading_infinity_data
        );

    show_result(
        "Heading Infinity Test",
        !heading_infinity_result
    );

    // Sequence Tracker Test
    agrirobot::SequenceTracker tracker;

    bool sequence_test_passed = true;

    // 第一次收到序號 1
    sequence_test_passed &=
        agrirobot::check_sequence(
            tracker, 1
        ) == agrirobot::SequenceResult::First;

    // 正常收到序號 2
    sequence_test_passed &=
        agrirobot::check_sequence(
            tracker, 2
        ) == agrirobot::SequenceResult::InOrder;

    // 跳過序號 3，收到 4
    sequence_test_passed &=
        agrirobot::check_sequence(
            tracker, 4
        ) == agrirobot::SequenceResult::Missing;

    // 再次收到序號 4
    sequence_test_passed &=
        agrirobot::check_sequence(
            tracker, 4
        ) == agrirobot::SequenceResult::Duplicate;

    // 收到較舊的序號 3
    sequence_test_passed &=
        agrirobot::check_sequence(
            tracker, 3
        ) == agrirobot::SequenceResult::OutOfOrder;

    show_result(
        "Sequence Tracker Test",
        sequence_test_passed
    );

    // Sequence Wrap-around Test
    agrirobot::SequenceTracker wrap_tracker;

    bool wrap_test_passed = true;

    // 初始化：收到最大序號
    wrap_test_passed &=
        agrirobot::check_sequence(
            wrap_tracker, 4294967295u
        ) == agrirobot::SequenceResult::First;

    // 最大序號之後，應該回到 0
    wrap_test_passed &=
        agrirobot::check_sequence(
            wrap_tracker, 0
        ) == agrirobot::SequenceResult::InOrder;

    // 接著收到 1
    wrap_test_passed &=
        agrirobot::check_sequence(
            wrap_tracker, 1
        ) == agrirobot::SequenceResult::InOrder;

    show_result(
        "Sequence Wrap-around Test",
        wrap_test_passed
    );

    // Infinity Speed Test
    vector<uint8_t> infinity_speed_data = {
        0x03, 0x7F, 0x80, 0x00, 0x00
    };

    agrirobot::CommandPayload infinity_command;

    bool infinity_speed_result =
        agrirobot::decode_command(
            infinity_speed_data,
            infinity_command
        );

    show_result(
        "Infinity Speed Test",
        !infinity_speed_result
    );

    // ========================================
    // 9. 測試統計
    // ========================================

    cout << "\n================================\n";
    cout << " Test Summary\n";
    cout << "================================\n";

    cout << "Passed: " << passed_tests << "\n";
    cout << "Failed: " << failed_tests << "\n";

    if (failed_tests == 0) {
        cout << "\nAll Enabled Tests Passed!\n";
        return 0;
    }
    else {
        cout << "\nSome Tests Failed!\n";
        return 1;
    }
}
