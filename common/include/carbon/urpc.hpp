/**
 ******************************************************************************
 * @file           urpc.hpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Dec. 2026
 * @brief          uRPC interface for the IPC
 ******************************************************************************
 * @attention
 * Copyright (c) 2022 Michele Viti.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */

#pragma once

#include <carbon/shared_memory.hpp>

namespace CARBON {

constexpr uint32_t URPC_MAGIC = 0x43505255; // "URPC"

enum class MessageType : uint8_t { Request, Response, Notification };

#pragma pack(push, 1)

struct FrameHeader {
    uint32_t magic{URPC_MAGIC};
    MessageType type;
};

struct RequestHeader {
    uint32_t token_id;
    uint16_t function_id;
    uint16_t payload_size;
};

struct ResponseHeader {
    uint32_t token_id;
    uint16_t function_id;
    uint16_t error_id;
    uint16_t payload_size;
};

struct NotificationHeader {
    uint16_t notification_id;
    uint16_t payload_size;
};

#pragma pack(pop)

} // namespace CARBON