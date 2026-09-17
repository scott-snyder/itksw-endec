// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>

#include "itksw/pix/endec/DataFormat.hpp"
#include "itksw/pix/endec/intf/Errors.hpp"

namespace itksw::pix::endec {

/**
 * @brief The result of a fetch operation from a DecStreamProvider.
 */
enum class FetchResult {
    /**
     * @brief The fetch operation was successful and the read pointer was advanced.
     */
    OKAY,
    /**
     * @brief The fetch operation reached the end of the data, so no read has taken place.
     */
    END_OF_DATA
};

/**
 * @brief The read position inside a bitstream split into multiple words.
 */
struct MemStreamState {
    /**
     * @brief The index of the current word in the stream.
     */
    size_t index;
    /**
     * @brief The current bit position in the word.
     *
     * It is counted from the least significant bit (LSB),
     * so 0 marks the end of the word, 1 is the last bit, 2 the second last bit, etc.
     */
    size_t bit;
};

/**
 * @brief Context for the data chunk being decoded by a memory stream provider.
 */
struct MemStreamContext {
    /**
     * @brief The data frames backing the stream provider.
     */
    std::span<const uint64_t> data;
    /**
     * @brief The number of payload bits in a frame.
     */
    size_t frame_size;
};

/**
 * @brief Optional context supplied when reporting a decoding error.
 */
struct ErrorContext {
    /**
     * @brief Data chunk being decoded.
     */
    MemStreamContext stream;
    /**
     * @brief Stream position where the error was detected.
     */
    MemStreamState position;
    /**
     * @brief Data format of the stream.
     */
    DataFormat format;
};

/**
 * @brief Concept for a DecStreamProvider, which provides the bits of an ITkPix stream.
 */
template <typename T>
concept DecStreamProvider = requires(T t, size_t n_bits, uint64_t* out, bool pad) {
    /** Read the next n_bits bits from the stream, without
     * advancing the read pointer.
     * If pad is true, fill missing bits with 0's
     * Returns, whether the operation was successful:
     * If pad=false: no success if reached end of data
     * If pad=true: always success
     */
    { t.peek(n_bits, out, pad) } -> std::same_as<bool>;
    /** Read the next n_bits bits from the stream,
     * advancing the read pointer.
     * Returns FetchResult, indicating the success.
     * Only if FetchResult is Okay the read pointer will be advanced.
     * If FetchResult is not Okay, the result should not be used.
     */
    { t.fetch(n_bits, out) } -> std::same_as<bool>;
    /** Advance the read pointer past the next n_bits bits without materializing them.
     * Semantically fetch() with the value discarded, but providers may skip the per-bit
     * extraction. Returns false (leaving the position unchanged) if the stream ends first.
     */
    { t.skip(n_bits) } -> std::same_as<bool>;
    /**
     * @brief Signal EOS to bit source, to e.g. skip the remaining 0's of the frame
     */
    { t.reached_eos() } -> std::same_as<std::optional<intf::EventErrorCode>>;
    /**
     * @brief Current read position in the stream.
     */
    { t.get_position() } -> std::same_as<MemStreamState>;
    /**
     * @brief Data context of the stream.
     */
    { t.get_context() } -> std::same_as<MemStreamContext>;
};

/**
 * @brief The state of the ITkPix decoder.
 */
enum class DecState {
    TAG,
    COL1,  // first 3 bit of col, indicating int_tag
    COL2,
    CTRL_BITS,
    ROW,
    HMAP,
    TOTS,
    EOS,  // finished, cleaning up
    DONE,
    ERROR  // when event is aborted
};

inline std::string to_string(const DecState STATE) {
    switch (STATE) {
        case DecState::TAG:
            return "TAG";
        case DecState::COL1:
            return "COL1";
        case DecState::COL2:
            return "COL2";
        case DecState::CTRL_BITS:
            return "CTRL_BITS";
        case DecState::ROW:
            return "ROW";
        case DecState::HMAP:
            return "HMAP";
        case DecState::TOTS:
            return "TOTS";
        case DecState::EOS:
            return "EOS";
        case DecState::DONE:
            return "DONE";
        case DecState::ERROR:
            return "ERROR";
        default:
            return "<unknown state>";
    }
}

/**
 * @brief The callback type for the ITkPix decoder, which selects which function is called in the output
 * callback.
 */
enum class DecCBType {
    /**
     * @brief Call the add_hit() function in the output callback.
     */
    HIT,
    /**
     * @brief Call the add_hmap() function in the output callback.
     */
    HITMAP_TOT,
    /**
     * @brief Call the add_qcore() function in the output callback.
     */
    QCORE_TOT,
    /**
     * @brief Don't call any hit-data related function, to e.g. check the stream for errors.
     */
    IGNORE
};

/**
 * @brief The type of token that can be decoded.
 */
enum class TokenType {
    /**
     * @brief The tag of the first event of a stream, which is used to identify the event.
     */
    TAG,
    /**
     * @brief The integer tag of an internal event, which is used to identify the event.
     */
    INT_TAG,
    /**
     * @brief The quarter core column index.
     */
    C_COL,
    /**
     * @brief The quarter core row index.
     */
    Q_ROW,
    /**
     * @brief The hitmap of a quarter core.
     */
    HITMAP,
    /**
     * @brief The ToT value of a pixel.
     */
    TOT,
    /**
     * @brief The 2 status bits is_last and is_neighbour.
     */
    CTRL
};

inline std::string to_string(const TokenType TT) {
    switch (TT) {
        case TokenType::TAG:
            return "Tag";
        case TokenType::INT_TAG:
            return "IntTag";
        case TokenType::C_COL:
            return "CCol";
        case TokenType::Q_ROW:
            return "QRow";
        case TokenType::HITMAP:
            return "Hitmap";
        case TokenType::TOT:
            return "ToT";
        case TokenType::CTRL:
            return "Ctrl";
        default:
            return "UNKNOWN";
    }
}

}  // namespace itksw::pix::endec
