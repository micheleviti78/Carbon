
/**
 ******************************************************************************
 * @file           result.hpp
 * @author         Michele Viti <micheleviti78@gmail.com>
 * @date           Jan. 2025
 * @brief          simulate std::expected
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

#include <carbon/error.hpp>

#include <new>
#include <utility>

template <typename T> class Result {
public:
    Result(const T &value) : success_(true) { new (&storage_.value_) T(value); }

    Result(T &&value) : success_(true) {
        new (&storage_.value_) T(std::move(value));
    }

    Result(const Error &errorInfo) : success_(false) {
        new (&storage_.errorInfo_) Error(errorInfo);
    }

    Result(Result &&other) : success_(other.success_) {
        if (success_)
            new (&storage_.value_) T(std::move(other.storage_.value_));
        else
            new (&storage_.errorInfo_) Error(other.storage_.errorInfo_);
    }

    Result(const Result &other) : success_(other.success_) {
        if (success_)
            new (&storage_.value_) T(other.storage_.value_);
        else
            new (&storage_.errorInfo_) Error(other.storage_.errorInfo_);
    }

    ~Result() {
        if (success_)
            storage_.value_.~T();
        else
            storage_.errorInfo_.~Error();
    }

    bool hasValue() const { return success_; }

    const T &value() const { return storage_.value_; }

    T &value() { return storage_.value_; }

    const Error &error() const { return storage_.errorInfo_; }

private:
    union Storage {
        T value_;
        Error errorInfo_;

        Storage() {}
        ~Storage() {}
    } storage_;

    bool success_;
};

// Specialization for Result<void>I
template <> class Result<void> {
public:
    // Constructor for an error result
    Result(const Error &errorInfo) : errorInfo_(errorInfo) {}

    // Check if the result is an error
    bool isError() const { return errorInfo_ ? true : false; }

    // There is no value for Result<void>, so no value() method

    // Retrieve the error
    const Error &error() const { return errorInfo_; }

private:
    Error errorInfo_;
};