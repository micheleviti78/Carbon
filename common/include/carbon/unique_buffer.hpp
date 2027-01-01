/**
 ******************************************************************************
 * @file           unique_buffer.hpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Dec. 2026
 * @brief          unique buffer implementation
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

#include <carbon/common.hpp>

#include <cmsis_os.h>

namespace CARBON {
class UniqueBuffer {
public:
    UniqueBuffer() = default;
    UniqueBuffer(uint32_t size)
        : ptr_(static_cast<uint8_t *>(pvPortMalloc(size))),
          size_(ptr_ ? size : 0) {}
    ~UniqueBuffer() { reset(); }
    UniqueBuffer(UniqueBuffer &&other) noexcept
        : ptr_(other.ptr_), size_(other.size_) {
        other.ptr_ = nullptr;
        other.size_ = 0;
    }
    UniqueBuffer &operator=(UniqueBuffer &&other) {
        if (this != &other) {
            reset();
            ptr_ = other.ptr_;
            size_ = other.size_;
            other.ptr_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }
    PREVENT_COPY(UniqueBuffer);
    uint32_t getSize() const { return size_; }
    uint8_t *data() { return ptr_; }
    const uint8_t *data() const { return ptr_; }
    uint8_t &operator[](uint32_t index) {
        ASSERT(index < size_);
        return ptr_[index];
    }
    const uint8_t &operator[](uint32_t index) const {
        ASSERT(index < size_);
        return ptr_[index];
    }
    void reset() {
        vPortFree(ptr_);
        ptr_ = nullptr;
        size_ = 0;
    }
    explicit operator bool() const { return ptr_ != nullptr; }

private:
    uint8_t *ptr_{nullptr};
    uint32_t size_{0};
};
} // namespace CARBON