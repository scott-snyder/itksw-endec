// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
/*!
 *  @file Errors.hpp
 *  @brief Interfaces for ITkPix encoder error structs.
 */

#pragma once
#include <cstddef>
#include <cstdint>
#include <string>

namespace itksw::pix::endec::intf {

/// @brief Strategy requested by error callbacks after an encoding or decoding error.
enum class ErrorRecoveryStrategy {
    CONTINUE_DECODING = 0,  ///< Continue decoding the current event or stream.
    DROP_EVENT = 1          ///< Drop the rest of the current event.
};

/// @brief Encoding errors.
enum class OutputErrorCode {
    UNDEFINED = 0,          ///< undefined
    QCOL_RANGE_ERROR = 1,   ///< qcol out of range
    QROW_RANGE_ERROR = 2,   ///< qrow out of range
    QROW_ORDER_ERROR = 3,   ///< incorrect order of qrow
    WRONG_STATE_ERROR = 4,  ///< wrong state
    TOT_NOHIT_ERROR = 5     ///< appeared "no hit" ToT = 0xF, which should never appear
};

inline constexpr std::size_t OUTPUT_ERROR_COUNT = 6;

/**
 * @struct OutputError
 * @brief Callback on event decoding error.
 */
struct OutputError {
    OutputErrorCode code;  ///< error code
    uint8_t qcol;          ///< error qcol
    uint8_t qrow;          ///< error qrow

    std::string to_string() const {
        std::string result = "OutputError{code=";
        switch (code) {
            case OutputErrorCode::UNDEFINED:
                result += "UNDEFINED";
                break;
            case OutputErrorCode::QCOL_RANGE_ERROR:
                result += "QCOL_RANGE_ERROR";
                break;
            case OutputErrorCode::QROW_RANGE_ERROR:
                result += "QROW_RANGE_ERROR";
                break;
            case OutputErrorCode::QROW_ORDER_ERROR:
                result += "QROW_ORDER_ERROR";
                break;
            case OutputErrorCode::WRONG_STATE_ERROR:
                result += "WRONG_STATE_ERROR";
                break;
            case OutputErrorCode::TOT_NOHIT_ERROR:
                result += "TOT_NOHIT_ERROR";
                break;
            default:
                result += "UNKNOWN";
                break;
        }
        result += ",qcol=" + std::to_string(qcol);
        result += ",qrow=" + std::to_string(qrow);
        result += "}";
        return result;
    }
};

/// @brief Decoding errors.
enum class EventErrorCode {
    UNDEFINED = 0,                 ///< undefined
    DROPPED_FRAMES = 1,            ///< dropped 64 bit words
    NO_ZERO_CCOL = 2,              ///< no ccol = '000000' at the end of stream
    TRUNCATED_STREAM = 3,          ///< truncated stream
    QCOL_RANGE_ERROR = 4,          ///< qcol out of range
    QROW_RANGE_ERROR = 5,          ///< qrow out of range
    QROW_NOT_ASSIGNED = 6,         ///< qrow is not assigned
    QROW_ORDER_ERROR = 7,          ///< incorrect order of qrow
    WRONG_STATE_ERROR = 8,         ///< wrong state
    DATA_AFTER_EOS = 9,            ///< dropping data after EOS
    TOT_NOHIT_ERROR = 10,          ///< appeared "no hit" ToT = 0xF, which should never appear
    NON_64_BIT_ROUND_PACKET = 11,  ///< FELIX packet which is not multiple of 64bit
    INVALID_CHIP_ID = 12,          ///< unexpected chip ID received
    INVALID_SETTINGS = 13          ///< unsupported decoder settings
};

inline constexpr std::size_t EVENT_ERROR_COUNT = 14;

/**
 * @struct EventError
 * @brief Callback on event decoding error.
 */
struct EventError {
    EventErrorCode code;  ///< error code
    uint8_t qcol;         ///< error qcol
    uint8_t qrow;         ///< error qrow

    std::string to_string() const {
        std::string result = "EventError{code=";
        switch (code) {
            case EventErrorCode::UNDEFINED:
                result += "UNDEFINED";
                break;
            case EventErrorCode::DROPPED_FRAMES:
                result += "DROPPED_FRAMES";
                break;
            case EventErrorCode::NO_ZERO_CCOL:
                result += "NO_ZERO_CCOL";
                break;
            case EventErrorCode::TRUNCATED_STREAM:
                result += "TRUNCATED_STREAM";
                break;
            case EventErrorCode::QCOL_RANGE_ERROR:
                result += "QCOL_RANGE_ERROR";
                break;
            case EventErrorCode::QROW_RANGE_ERROR:
                result += "QROW_RANGE_ERROR";
                break;
            case EventErrorCode::QROW_NOT_ASSIGNED:
                result += "QROW_NOT_ASSIGNED";
                break;
            case EventErrorCode::QROW_ORDER_ERROR:
                result += "QROW_ORDER_ERROR";
                break;
            case EventErrorCode::WRONG_STATE_ERROR:
                result += "WRONG_STATE_ERROR";
                break;
            case EventErrorCode::DATA_AFTER_EOS:
                result += "DATA_AFTER_EOS";
                break;
            case EventErrorCode::TOT_NOHIT_ERROR:
                result += "TOT_NOHIT_ERROR";
                break;
            case EventErrorCode::NON_64_BIT_ROUND_PACKET:
                result += "NON_64_BIT_ROUND_PACKET";
                break;
            case EventErrorCode::INVALID_CHIP_ID:
                result += "INVALID_CHIP_ID";
                break;
            case EventErrorCode::INVALID_SETTINGS:
                result += "INVALID_SETTINGS";
                break;
            default:
                result += "UNKNOWN";
                break;
        }
        result += ",qcol=" + std::to_string(qcol);
        result += ",qrow=" + std::to_string(qrow);
        result += "}";
        return result;
    }
};

}  // namespace itksw::pix::endec::intf
