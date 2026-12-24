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

#include <carbon/diag.hpp>
#include <carbon/sync.hpp>
#include <carbon/urpc.hpp>

namespace CARBON {

BinarySemaphore uRPCNotification;

alignas(RequestSlot) static uint8_t
    requestStorage[sizeof(RequestSlot) * N_uRPC_REQUESTS];

uRPCFuture::uRPCFuture(RequestSlot &requestSlot,
                       inplace_function<void(uint32_t)> releaseRequestSlot)
    : requestSlot_(requestSlot), releaseRequestSlot_(releaseRequestSlot) {}

uRPCFuture::uRPCFuture(uRPCFuture &&future)
    : requestSlot_(future.requestSlot_),
      releaseRequestSlot_(std::move(future.releaseRequestSlot_)) {
    future.ownsSlot_ = false;
}

uRPCFuture::~uRPCFuture() {
    if (!ownsSlot_)
        return;
    bool isToRelease{false};
    {
        LockGuard<Mutex> lockGuard(requestSlot_.mutex);
        requestSlot_.futureAlive = false;
        if (requestSlot_.responseReceived)
            isToRelease = true;
    }
    if (isToRelease) {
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

bool uRPCFuture::get(void *data, uint32_t size) {
#ifdef CORE_CM7 /*CM7*/
/*copy data from uPRCCM7Fifo*/
#else /*CM4*/
/*copy data from uPRCCM4Fifo*/
#endif
    return true;
}

uRPC::uRPC() : Thread("uRPC"), requestPool_(requestAllocator_) {}

bool uRPC::init() {
    requestPool_.init(reinterpret_cast<uint32_t>(requestStorage),
                      sizeof(requestStorage));
    RequestSlot *request;
    uint8_t *memory;
    for (uint32_t i = 0; i < N_uRPC_REQUESTS; i++) {
        auto res = requestPool_.allocate(&memory);
        if (!res || !memory) {
            RAW_DIAG(uRPC_DIAG "init error: cannot allocate request %lu", i);
            return false;
        }
        request = reinterpret_cast<RequestSlot *>(memory);
        new (request) RequestSlot();
        request->tokenId = i;
        res = requestPool_.free(reinterpret_cast<uint8_t *>(request));
        if (!res) {
            RAW_DIAG(uRPC_DIAG "init error: cannot free request %lu", i);
            return false;
        }
    }
    mutex_.init();
    uRPCNotification.init();
    return true;
}

Result<uRPCFuture> uRPC::request(uPRC_FUNCTION_ID function_id, void *data,
                                 uint32_t size) {
    uint8_t *memory;
    auto res = requestPool_.allocate(&memory);
    if (!res || !memory) {
        RAW_DIAG(uRPC_DIAG "cannot allocate request with function id %u",
                 static_cast<uint16_t>(function_id));

        return InternalError;
    }
    auto *request = reinterpret_cast<RequestSlot *>(memory);
    configureRequestSlot(request);
    inplace_function<void(uint32_t)> release = [this](uint32_t id) {
        return releaseRequestSlot(id);
    };
    uRPCFuture future(*request, release);
#ifdef CORE_CM7 /*CM7*/
/*push data into uPRCCM7Fifo and notify CM4*/
#else /*CM4*/
/*push data into uPRCCM4Fifo and notify CM7*/
#endif
    return future;
}

void uRPC::configureRequestSlot(RequestSlot *request) {
    request->semaphore.deinit();
    request->semaphore.init();

    request->mutex.deinit();
    request->mutex.init();

    request->errorId = uPRC_ERROR_ID::OK;
    request->data = nullptr;
    request->size = 0;
    request->responseReceived = false;
    request->futureAlive = true;
    {
        LockGuard<Mutex> lockGuard(mutex_);
        requestSlotAllocated_[request->tokenId] = request;
    }
}

void uRPC::run() {
    /*the fucntion runs in a separate thread waiting on notifcation from CM4
     * in order to pull from uPRCCM7Fifo*/
}

void uRPC::releaseRequestSlot(uint32_t tokenId) {
    if (tokenId >= N_uRPC_REQUESTS) {
        RAW_DIAG(uRPC_DIAG "token not valid! %lu", tokenId);
        return;
    }
    RequestSlot *requestSlot;
    {
        LockGuard<Mutex> lockGuard(mutex_);
        requestSlot = requestSlotAllocated_[tokenId];

        if (!requestSlot) {
            RAW_DIAG(uRPC_DIAG "cannot release request slot %lu", tokenId);
            return;
        }

        requestSlotAllocated_[tokenId] = nullptr;
    }
    if (!requestPool_.free(reinterpret_cast<uint8_t *>(requestSlot))) {
        RAW_DIAG(uRPC_DIAG "cannot free request slot %lu", tokenId);
    }
}

bool uRPC::setRequestHanlder(uPRC_FUNCTION_ID function_id,
                             const RequestHandler &handler) {
    LockGuard<Mutex> lockGuard(mutex_);
    auto id = static_cast<uint32_t>(function_id);
    if (requestHandlerList_[id]) {
        RAW_DIAG(uRPC_DIAG "handler for function_id %lu alreadz set", id);
        return false;
    }
    requestHandlerList_[id] = handler;
    return true;
}

static uRPC uRPCInstance;

uRPC &getURPC() { return uRPCInstance; }

} // namespace CARBON