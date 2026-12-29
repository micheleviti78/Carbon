/**
 ******************************************************************************
 * @file           urpc.cpp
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

#include <carbon/common.hpp>
#include <carbon/diag.hpp>
#include <carbon/hsem.hpp>
#include <carbon/sync.hpp>
#include <carbon/urpc.hpp>

namespace CARBON {
#ifdef CORE_CM7 /*CM7*/
#define SEND_BUFFER_LOCK hsemURPCCM7Buffer
#define SEND_BUFFER_CLASS uPRCCM7FifoClass
#define SEND_BUFFER uPRCCM7Fifo
#define RECEIVE_BUFFER_LOCK hsemURPCCM4Buffer
#define RECEIVE_BUFFER_CLASS uPRCCM4FifoClass
#define RECEIVE_BUFFER uPRCCM4Fifo
#define NOTIFY_CPU hsemURPCCM4Notification
#else /*CM4*/
#define SEND_BUFFER_LOCK hsemURPCCM4Buffer
#define SEND_BUFFER_CLASS uPRCCM4FifoClass
#define SEND_BUFFER uPRCCM4Fifo
#define RECEIVE_BUFFER_LOCK hsemURPCCM7Buffer
#define RECEIVE_BUFFER_CLASS uPRCCM7FifoClass
#define RECEIVE_BUFFER uPRCCM7Fifo
#define NOTIFY_CPU hsemURPCCM7Notification
#endif

const char *strTest = "Hakuna Matata";

BinarySemaphore uRPCNotification;

alignas(RequestSlot) static uint8_t
    requestStorage[sizeof(RequestSlot) * N_uRPC_REQUESTS];

Mutex RequestSlot::mutex;

uRPCFuture::uRPCFuture(RequestSlot &requestSlot,
                       inplace_function<void(uint32_t)> releaseRequestSlot)
    : requestSlot_(requestSlot), releaseRequestSlot_(releaseRequestSlot) {
    // DIAG(uRPC_DIAG "future created");
}

uRPCFuture::uRPCFuture(uRPCFuture &&future)
    : requestSlot_(future.requestSlot_),
      releaseRequestSlot_(std::move(future.releaseRequestSlot_)) {
    future.ownsSlot_ = false;
    // DIAG(uRPC_DIAG "future moved");
}

uRPCFuture::~uRPCFuture() {
    // DIAG(uRPC_DIAG "uRPC future destructor");
    if (!ownsSlot_)
        return;
    // DIAG(uRPC_DIAG "uRPC future owns request slot");
    bool isToRelease{false};
    {
        LockGuard<Mutex> lockGuard(RequestSlot::mutex);
        requestSlot_.futureAlive = false;
        if (requestSlot_.responseReceived)
            isToRelease = true;
    }
    if (isToRelease) {
        // DIAG(uRPC_DIAG "uRPC future realeasing request slot");
        releaseRequestSlot_(requestSlot_.tokenId);
#ifdef CORE_CM7 /*CM7*/
/*free here the data in uPRCCM7Fifo*/
#else /*CM4*/
/*free here the data in uPRCCM4Fifo*/
#endif
    }
}

uPRC_ERROR_ID uRPCFuture::wait() {
    requestSlot_.semaphore.acquire();
    return requestSlot_.errorId;
}

UniqueBuffer uRPCFuture::get() { return std::move(requestSlot_.buffer); }

uRPC::uRPC() : Thread("uRPC"), requestPool_(requestAllocator_) {}

bool uRPC::init() {
    requestPool_.init(reinterpret_cast<uint32_t>(requestStorage),
                      sizeof(requestStorage));
    RequestSlot *request;
    uint8_t *memory[N_uRPC_REQUESTS];
    for (uint32_t i = 0; i < N_uRPC_REQUESTS; i++) {
        auto res = requestPool_.allocate(&memory[i]);
        if (!res || !memory[i]) {
            DIAG(uRPC_DIAG "init error: cannot allocate request %lu", i);
            return false;
        }
        // DIAG(uRPC_DIAG "allocate in init %p", memory[i]);
        request = reinterpret_cast<RequestSlot *>(memory[i]);
        new (request) RequestSlot();
        request->tokenId = i;
        RequestSlot::mutex.init();
    }
    for (uint32_t i = 0; i < N_uRPC_REQUESTS; i++) {
        auto res = requestPool_.free(reinterpret_cast<uint8_t *>(memory[i]));
        if (!res) {
            DIAG(uRPC_DIAG "init error: cannot free request %lu", i);
            return false;
        }
    }

    uRPCNotification.init();
    // DIAG(uRPC_DIAG "init urpc done");
    return true;
}

Result<uRPCFuture> uRPC::request(uPRC_FUNCTION_ID function_id, const void *data,
                                 uint32_t size) {
    uint8_t *memory;
    auto res = requestPool_.allocate(&memory);
    if (!res || !memory) {
        DIAG(uRPC_DIAG "cannot allocate request with function id %u",
             static_cast<uint16_t>(function_id));

        return InternalError;
    }
    auto *request = reinterpret_cast<RequestSlot *>(memory);
    // DIAG(uRPC_DIAG "request->token %lu", request->tokenId);

    configureRequestSlot(request);
    inplace_function<void(uint32_t)> release = [this](uint32_t id) {
        return releaseRequestSlot(id);
    };
    uRPCFuture future(*request, release);

    if (!pushRequest(request->tokenId, function_id,
                     static_cast<const uint8_t *>(data), size)) {
        DIAG(uRPC_DIAG "failed to push reqest function id %lu and token %lu",
             static_cast<uint32_t>(function_id), request->tokenId);
        releaseRequestSlot(request->tokenId);
        return InternalError;
    }

    return future;
}

bool uRPC::pushRequest(uint32_t token, uPRC_FUNCTION_ID functionID,
                       const void *data, uint32_t dataSize) {
    FrameHeader frameHeader;
    RequestHeader requestHeader;
    frameHeader.type = MessageType::Request;
    requestHeader.tokenId = token;
    requestHeader.functionId = functionID;
    requestHeader.payloadSize = dataSize;

    uint32_t lengthFrame = sizeof(FrameHeader);
    uint32_t lengthRequest = sizeof(RequestHeader);

    uint32_t totalSize = lengthFrame + lengthRequest + dataSize;

    SEND_BUFFER_CLASS::ContextPush context(SEND_BUFFER, totalSize,
                                           SEND_BUFFER_LOCK);

    if (context.isOverflow()) {
        DIAG(uRPC_DIAG "cannot allocate request message");
        return false;
    }

    if (!pushIntoBuffer(context,
                        reinterpret_cast<const uint8_t *>(&frameHeader),
                        lengthFrame)) {
        DIAG(uRPC_DIAG "cannot push frame header for request");
        return false;
    }

    if (!pushIntoBuffer(context,
                        reinterpret_cast<const uint8_t *>(&requestHeader),
                        lengthRequest)) {
        DIAG(uRPC_DIAG "cannot push request header for request");
        return false;
    }

    if (!pushIntoBuffer(context, reinterpret_cast<const uint8_t *>(data),
                        dataSize)) {
        DIAG(uRPC_DIAG "cannot push request data");
        return false;
    }

    // DIAG(uRPC_DIAG "total data size sent %lu", totalSize);

    NOTIFY_CPU.get();
    NOTIFY_CPU.release();

    return true;
}

bool uRPC::pushIntoBuffer(SEND_BUFFER_CLASS::ContextPush &context,
                          const uint8_t *data, uint32_t size) {
    for (uint32_t i = 0; i < size; i++) {
        if (!context.push(data[i]))
            return false;
    }
    return true;
}

void uRPC::configureRequestSlot(RequestSlot *request) {
    LockGuard<Mutex> lockGuard(RequestSlot::mutex);
    request->semaphore.deinit();
    request->semaphore.init();
    request->errorId = uPRC_ERROR_ID::OK;
    request->responseReceived = false;
    request->futureAlive = true;

    requestSlotAllocated_[request->tokenId] =
        reinterpret_cast<uint32_t>(request);

    // DIAG(uRPC_DIAG "configureRequestSlot: request->tokenId %lu",
    //      request->tokenId);
    // DIAG(uRPC_DIAG
    //      "configureRequestSlot: requestSlotAllocated_[request->tokenId] %lu",
    //      requestSlotAllocated_[request->tokenId]);
}

void uRPC::run() {
    DIAG(uRPC_DIAG "running loop");
    while (1) {
        uRPCNotification.acquire();
        {
            RECEIVE_BUFFER_CLASS::ContextPull context(RECEIVE_BUFFER,
                                                      RECEIVE_BUFFER_LOCK);
            pullMessage(context);
        }
    }
}

bool uRPC::pullMessage(RECEIVE_BUFFER_CLASS::ContextPull &context) {
    uint32_t dataLengthByte1;
    uint32_t dataLengthByte2;
    uint32_t dataPtr1;
    uint32_t dataPtr2;

    context.getDataLengthByte(dataLengthByte1, dataLengthByte2);
    context.getDataPtr(dataPtr1, dataPtr2);

    // DIAG(uRPC_DIAG "dataLengthByte1 %lu", dataLengthByte1);
    // DIAG(uRPC_DIAG "dataLengthByte2 %lu", dataLengthByte2);

    const size_t len1 = dataLengthByte1;
    const size_t len2 = dataLengthByte2;

    // if ((dataLengthByte1 + dataLengthByte2) != 27)
    //     carbon_assert(__LINE__, __FILE__, "error in the buffer");

    const uint8_t *ptr1 = reinterpret_cast<const uint8_t *>(dataPtr1);
    const uint8_t *ptr2 = reinterpret_cast<const uint8_t *>(dataPtr2);

    if ((len1 && !ptr1) || (len2 && !ptr2)) {
        DIAG(uRPC_DIAG "no data available");
        return false;
    }

    const size_t available = len1 + len2;
    size_t offset = 0;

    while (offset < available) {
        const size_t remaining = available - offset;

        // FrameHeader
        if (remaining < sizeof(FrameHeader)) {
            DIAG(uRPC_DIAG "incomplete frame header");
            return false;
        }

        FrameHeader frameHeader;

        if (!copyOut(ptr1, len1, ptr2, len2, offset, &frameHeader,
                     sizeof(frameHeader)))
            return false;

        if (frameHeader.magic != uRPC_MAGIC) {
            DIAG(uRPC_DIAG "magic number not matching");
            return false;
        }

        size_t messageSize = sizeof(FrameHeader);

        // Message Handler
        switch (frameHeader.type) {

        case MessageType::Request: {
            const size_t requestOffset = offset + messageSize;

            if (remaining - messageSize < sizeof(RequestHeader)) {
                DIAG(uRPC_DIAG "incomplete request header");
                return false;
            }

            RequestHeader requestHeader;

            if (!copyOut(ptr1, len1, ptr2, len2, requestOffset, &requestHeader,
                         sizeof(requestHeader)))
                return false;

            messageSize += sizeof(RequestHeader);

            if (requestHeader.payloadSize > remaining - messageSize) {
                DIAG(uRPC_DIAG "incomplete request payload");
                return false;
            }

            if (requestHeader.payloadSize > 0) {
                UniqueBuffer payload(requestHeader.payloadSize);

                if (!payload.data()) {
                    DIAG(uRPC_DIAG "error allocation for request data");
                    return false;
                }

                const size_t payloadOffset = offset + messageSize;

                if (!copyOut(ptr1, len1, ptr2, len2, payloadOffset,
                             payload.data(), requestHeader.payloadSize)) {
                    return false;
                }

                // DIAG(uRPC_DIAG "got echo");
                FrameHeader frameResponse;
                frameResponse.type = MessageType::Response;
                ResponseHeader response;
                response.tokenId = requestHeader.tokenId;
                response.functionId = requestHeader.functionId;
                UniqueBuffer responsePayload;
                if (requestHeader.functionId == uPRC_FUNCTION_ID::ECHO) {
                    response.payloadSize = requestHeader.payloadSize;
                    responsePayload = std::move(payload);
                    response.errorId = uPRC_ERROR_ID::OK;
                } else {
                    auto index = static_cast<uint32_t>(response.functionId);
                    auto handler = requestHandlerList_[index];
                    if (!handler) {
                        response.errorId = uPRC_ERROR_ID::NO_REQUEST_HANDLER;
                        response.payloadSize = 0;
                    } else {
                        auto res = handler(std::move(payload));
                        if (!res.hasValue()) {
                            response.errorId = uPRC_ERROR_ID::INTERNAL_ERROR;
                            response.payloadSize = 0;
                        } else {
                            responsePayload = std::move(res.value());
                        }
                    }
                }
                uint32_t totalSize = response.payloadSize +
                                     sizeof(FrameHeader) +
                                     sizeof(ResponseHeader);
                SEND_BUFFER_CLASS::ContextPush contextResponse(
                    SEND_BUFFER, totalSize, SEND_BUFFER_LOCK);

                if (contextResponse.isOverflow()) {
                    DIAG(uRPC_DIAG "cannot allocate response message");
                    return false;
                }

                if (!pushIntoBuffer(
                        contextResponse,
                        reinterpret_cast<const uint8_t *>(&frameResponse),
                        sizeof(FrameHeader))) {
                    DIAG(uRPC_DIAG "cannot push frame header for response");
                    return false;
                }

                if (!pushIntoBuffer(
                        contextResponse,
                        reinterpret_cast<const uint8_t *>(&response),
                        sizeof(ResponseHeader))) {
                    DIAG(uRPC_DIAG "cannot push response header");
                    return false;
                }

                if (responsePayload.data() && responsePayload.getSize() > 0)
                    if (!pushIntoBuffer(contextResponse,
                                        reinterpret_cast<const uint8_t *>(
                                            responsePayload.data()),
                                        responsePayload.getSize())) {
                        DIAG(uRPC_DIAG "cannot push response data");
                        return false;
                    }
                NOTIFY_CPU.get();
                NOTIFY_CPU.release();
            }

            messageSize += requestHeader.payloadSize;

            break;
        }

        case MessageType::Response: {
            // DIAG(uRPC_DIAG "got a response");
            const size_t responseOffset = offset + messageSize;

            if (remaining - messageSize < sizeof(ResponseHeader)) {
                DIAG(uRPC_DIAG "incomplete response header");
                return false;
            }

            ResponseHeader responseHeader;

            if (!copyOut(ptr1, len1, ptr2, len2, responseOffset,
                         &responseHeader, sizeof(responseHeader)))
                return false;

            DIAG(uRPC_DIAG "got a response, function id %lu, token %lu",
                 static_cast<uint32_t>(responseHeader.functionId),
                 responseHeader.tokenId);

            messageSize += sizeof(ResponseHeader);

            if (responseHeader.payloadSize > remaining - messageSize) {
                DIAG(uRPC_DIAG "incomplete response payload");
                return false;
            }

            UniqueBuffer payload;

            if (responseHeader.payloadSize > 0) {
                UniqueBuffer payloadTemp(responseHeader.payloadSize);

                if (!payloadTemp.data()) {
                    DIAG(uRPC_DIAG "error allocation for request data");
                    return false;
                }

                const size_t payloadOffset = offset + messageSize;

                if (!copyOut(ptr1, len1, ptr2, len2, payloadOffset,
                             payloadTemp.data(), responseHeader.payloadSize)) {
                    return false;
                }

                payload = std::move(payloadTemp);
            }

            // DIAG(uRPC_DIAG "%s",
            //      reinterpret_cast<const char *>(payload.data()));
            uint32_t token = responseHeader.tokenId;
            bool isToRelease = false;
            {
                LockGuard<Mutex> lockGuard(RequestSlot::mutex);
                // DIAG(uRPC_DIAG "token %lu", token);
                // DIAG(uRPC_DIAG "requestSlotAllocated_[token] %lu",
                //  requestSlotAllocated_[token]);
                if (!requestSlotAllocated_[token]) {
                    DIAG(uRPC_DIAG "no request with token %lu", token);
                    return true;
                }
                auto *requestSlot = reinterpret_cast<RequestSlot *>(
                    requestSlotAllocated_[token]);
                requestSlot->responseReceived = true;
                if (!requestSlot->futureAlive)
                    isToRelease = true;
                else {
                    requestSlot->errorId = responseHeader.errorId;
                    requestSlot->buffer = std::move(payload);
                    // DIAG(uRPC_DIAG "releasing future");
                    requestSlot->semaphore.release();
                }
            }
            if (isToRelease)
                releaseRequestSlot(token);

            messageSize += responseHeader.payloadSize;
            break;
        }
        case MessageType::Notification:
            /* to be implemented */
            break;

        default:
            DIAG(uRPC_DIAG "unknown message type");
            return false;
        }

        offset += messageSize;
    }

    return true;
}

void uRPC::releaseRequestSlot(uint32_t tokenId) {
    if (tokenId >= N_uRPC_REQUESTS) {
        DIAG(uRPC_DIAG "token not valid! %lu", tokenId);
        return;
    }
    RequestSlot *requestSlot;
    {
        LockGuard<Mutex> lockGuard(RequestSlot::mutex);

        if (!requestSlotAllocated_[tokenId]) {
            DIAG(uRPC_DIAG "cannot release request slot %lu", tokenId);
            return;
        }

        requestSlot =
            reinterpret_cast<RequestSlot *>(requestSlotAllocated_[tokenId]);

        requestSlotAllocated_[tokenId] = 0;

        requestSlot->buffer.reset();

        if (!requestPool_.free(reinterpret_cast<uint8_t *>(requestSlot))) {
            DIAG(uRPC_DIAG "cannot free request slot %lu", tokenId);
        }
    }
}

bool uRPC::setRequestHanlder(uPRC_FUNCTION_ID function_id,
                             const RequestHandler &handler) {
    auto id = static_cast<uint32_t>(function_id);
    if (requestHandlerList_[id]) {
        DIAG(uRPC_DIAG "handler for function_id %lu alreadz set", id);
        return false;
    }
    requestHandlerList_[id] = handler;
    return true;
}

static uRPC uRPCInstance;

uRPC &getURPC() { return uRPCInstance; }

} // namespace CARBON