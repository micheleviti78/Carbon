/**
 ******************************************************************************
 * @file           urpc.hpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Dec. 2026
 * @brief          uRPC interface for the IPC
 ******************************************************************************
 * @attention
 * Copyright (c) 2022-2027 Michele Viti.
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
#include <carbon/pool.hpp>
#include <carbon/result.hpp>
#include <carbon/semaphore.hpp>
#include <carbon/shared_memory.hpp>
#include <carbon/thread.hpp>
#include <carbon/unique_buffer.hpp>

#ifdef CORE_CM7 /*CM7*/
#define SEND_BUFFER_LOCK hsemURPCCM7Buffer
#define SEND_BUFFER_CLASS uRPCCM7FifoClass
#define SEND_BUFFER uRPCCM7Fifo
#define RECEIVE_BUFFER_LOCK hsemURPCCM4Buffer
#define RECEIVE_BUFFER_CLASS uRPCCM4FifoClass
#define RECEIVE_BUFFER uRPCCM4Fifo
#define NOTIFY_CPU hsemURPCCM4Notification
#else /*CM4*/
#define SEND_BUFFER_LOCK hsemURPCCM4Buffer
#define SEND_BUFFER_CLASS uRPCCM4FifoClass
#define SEND_BUFFER uRPCCM4Fifo
#define RECEIVE_BUFFER_LOCK hsemURPCCM7Buffer
#define RECEIVE_BUFFER_CLASS uRPCCM7FifoClass
#define RECEIVE_BUFFER uRPCCM7Fifo
#define NOTIFY_CPU hsemURPCCM7Notification
#endif

namespace CARBON {
extern BinarySemaphore uRPCNotification;

constexpr uint32_t uRPC_MAGIC = 0x43505255; // "URPC"

constexpr uint32_t N_uRPC_REQUESTS = 8;
constexpr uint32_t N_uRPC_OBSERVERS = 8;

enum class MessageType : uint8_t { Notification, Request, Response };
enum class uRPC_FUNCTION_ID : uint16_t { ECHO, DUMMY, FUNCTION_ID_COUNT };
enum class uRPC_ERROR_ID : uint16_t { OK, NO_REQUEST_HANDLER, INTERNAL_ERROR };
enum class uRPC_NOTIFICATION_ID : uint16_t { DUMMY, NOTIFICATION_ID_COUNT };

constexpr uint16_t functionIDCount =
    static_cast<size_t>(uRPC_FUNCTION_ID::FUNCTION_ID_COUNT);

constexpr uint16_t notificationIDCount =
    static_cast<size_t>(uRPC_NOTIFICATION_ID::NOTIFICATION_ID_COUNT);

using RequestHandler =
    inplace_function<Result<UniqueBuffer>(UniqueBuffer buffer)>;

struct RequestSlot {
    BinarySemaphore semaphore;
    static Mutex mutex;
    uint32_t tokenId{0};
    uRPC_ERROR_ID errorId{uRPC_ERROR_ID::OK};
    UniqueBuffer buffer;
    bool responseReceived{false};
    bool futureAlive{false};
};

#pragma pack(push, 1)

struct FrameHeader {
    uint32_t magic{uRPC_MAGIC};
    MessageType type{MessageType::Notification};
};

struct RequestHeader {
    uint32_t tokenId{0};
    uRPC_FUNCTION_ID functionId{uRPC_FUNCTION_ID::DUMMY};
    uint32_t payloadSize{0};
};

struct ResponseHeader {
    uint32_t tokenId{0};
    uRPC_FUNCTION_ID functionId{uRPC_FUNCTION_ID::DUMMY};
    uRPC_ERROR_ID errorId{uRPC_ERROR_ID::OK};
    uint32_t payloadSize{0};
};

struct NotificationHeader {
    uRPC_NOTIFICATION_ID notificationId{uRPC_NOTIFICATION_ID::DUMMY};
    uint32_t payloadSize{0};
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
    uRPC_ERROR_ID wait();
    UniqueBuffer get();

private:
    RequestSlot &requestSlot_;
    inplace_function<void(uint32_t)> releaseRequestSlot_;
    bool ownsSlot_{true};
};

class Observer {
public:
    ~Observer() = default;
    PREVENT_COPY_AND_MOVE(Observer);
    void wait();
    UniqueBuffer get();
    static Result<Observer *> getObserver(uRPC_NOTIFICATION_ID id);
    static bool initObserver();

    friend class uRPC;

private:
    Observer() = default;
    static bool isInit;
    static Mutex mutex;
    BinarySemaphore semaphore_;
    UniqueBuffer buffer_;
    uRPC_NOTIFICATION_ID notificationID_{uRPC_NOTIFICATION_ID::DUMMY};
};

class uRPC : public Thread {
public:
    uRPC();
    ~uRPC() = default;
    PREVENT_COPY_AND_MOVE(uRPC)
    void run() override;
    bool init();
    Result<uRPCFuture> request(uRPC_FUNCTION_ID function_id, const void *data,
                               uint32_t size);
    bool setRequestHanlder(uRPC_FUNCTION_ID function_id,
                           const RequestHandler &handler);
    bool subscribe(Observer *observer);
    bool notify(UniqueBuffer buffer, uRPC_NOTIFICATION_ID id);

private:
    using RequestAllocator =
        MemoryAllocatorRaw<sizeof(RequestSlot), alignof(RequestSlot)>;

    RequestAllocator requestAllocator_;
    MemoryPoolRaw<RequestAllocator, Mutex, N_uRPC_REQUESTS> requestPool_;
    uint32_t requestSlotAllocated_[N_uRPC_REQUESTS]{0};
    void releaseRequestSlot(uint32_t tokenId);
    void configureRequestSlot(RequestSlot *request);
    bool pushRequest(uint32_t token, uRPC_FUNCTION_ID functionID,
                     const void *data, uint32_t dataSize);
    bool pushIntoBuffer(SEND_BUFFER_CLASS::ContextPush &context,
                        const uint8_t *data, uint32_t size);
    RequestHandler requestHandlerList_[functionIDCount]{nullptr};
    bool pullMessage(RECEIVE_BUFFER_CLASS::ContextPull &context);
    Observer *observerList_[notificationIDCount][N_uRPC_OBSERVERS]{nullptr};
};

uRPC &getURPC();

} // namespace CARBON

#undef SEND_BUFFER_LOCK
#undef SEND_BUFFER_CLASS
#undef SEND_BUFFER
#undef RECEIVE_BUFFER_LOCK
#undef RECEIVE_BUFFER_CLASS
#undef RECEIVE_BUFFER
#undef NOTIFY_CPU