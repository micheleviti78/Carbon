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

#include <carbon/inplace_function.hpp>
#include <carbon/mutex.hpp>
#include <carbon/result.hpp>
#include <carbon/semaphore.hpp>
#include <carbon/shared_memory.hpp>
#include <carbon/thread.hpp>

namespace CARBON {
extern BinarySemaphore uRPCNotification;

constexpr uint32_t uRPC_MAGIC = 0x43505255; // "URPC"

constexpr uint32_t N_uRPC_REQUESTS = 8;

enum class MessageType : uint8_t { Request, Response, Notification };
enum class uPRC_FUNCTION_ID : uint16_t { ECHO, FUNCTION_ID_COUNT };
enum class uPRC_ERROR_ID : uint16_t { OK, INTERNAL_ERROR };

constexpr uint16_t functionIDCount =
    static_cast<size_t>(uPRC_FUNCTION_ID::FUNCTION_ID_COUNT);

using RequestHandler = inplace_function<uPRC_ERROR_ID(
    uint8_t *requestData, uint32_t requestDataSize, uint8_t **responseData,
    uint32_t *responseDataSize)>;

struct RequestSlot {
    BinarySemaphore semaphore;
    Mutex mutex;
    uint32_t tokenId{0};
    uPRC_ERROR_ID errorId{uPRC_ERROR_ID::OK};
    uint8_t *data{nullptr};
    uint32_t size{0};
    bool responseReceived{false};
    bool futureAlive{false};
};

#pragma pack(push, 1)

struct FrameHeader {
    uint32_t magic{uRPC_MAGIC};
    MessageType type;
};

struct RequestHeader {
    uint32_t tokenId;
    uPRC_FUNCTION_ID functionId;
    uint16_t payloadSize;
};

struct ResponseHeader {
    uint32_t token_id;
    uPRC_FUNCTION_ID functionId;
    uPRC_ERROR_ID errorId;
    uint16_t payloadSize;
};

struct NotificationHeader {
    uint16_t notificationId;
    uint16_t payloadSize;
};

#pragma pack(pop)

class uRPCFuture {
public:
    uRPCFuture(RequestSlot &requestSlot,
               inplace_function<void(uint32_t)> releaseRequestSlot);
    ~uRPCFuture();
    PREVENT_COPY(uRPCFuture)
    uRPCFuture &operator=(uRPCFuture &&) = delete;
    uRPCFuture(uRPCFuture &&future);
    uPRC_ERROR_ID wait();
    bool get(void *data, uint32_t size);

private:
    RequestSlot &requestSlot_;
    inplace_function<void(uint32_t)> releaseRequestSlot_;
    bool ownsSlot_{true};
};

class uRPC : public Thread {
public:
    uRPC();
    ~uRPC() = default;
    PREVENT_COPY_AND_MOVE(uRPC)
    void run() override;
    bool init();
    Result<uRPCFuture> request(uPRC_FUNCTION_ID function_id, void *data,
                               uint32_t size);
    bool setRequestHanlder(uPRC_FUNCTION_ID function_id,
                           const RequestHandler &handler);

private:
    using RequestAllocator =
        MemoryAllocatorRaw<sizeof(RequestSlot), alignof(RequestSlot)>;

    RequestAllocator requestAllocator_;
    MemoryPoolRaw<RequestAllocator, Mutex, N_uRPC_REQUESTS> requestPool_;
    RequestSlot *requestSlotAllocated_[N_uRPC_REQUESTS]{};
    void releaseRequestSlot(uint32_t tokenId);
    void configureRequestSlot(RequestSlot *request);
    Mutex mutex_;
    RequestHandler requestHandlerList_[functionIDCount];
};

uRPC &getURPC();

} // namespace CARBON