#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "itksw/pix/endec/intf/EventCallback.hpp"

namespace itksw::pix::endec {

/**
 * @brief The result of a fetch operation from a DecStreamProvider.
 */
enum class FetchResult {
    /**
     * @brief The fetch operation was successful and the read pointer was advanced.
     */
    Okay,
    /**
     * @brief Not used anymore...
     */
    EndOfStream,
    /**
     * @brief The fetch operation reached the end of the data, so no read has taken place.
     */
    EndOfData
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
    { t.fetch(n_bits, out) } -> std::same_as<FetchResult>;
    /**
     * @brief Signal EOS to bit source, to e.g. skip the remaining 0's of the frame
     */
    { t.reached_eos() } -> std::same_as<std::optional<intf::EventError::error_t>>;
};

/**
 * @brief The state of the ITkPix decoder.
 */
enum class DecState {
    TAG,
    COL1, // first 3 bit of col, indicating int_tag
    COL2,
    CTRL_BITS,
    ROW,
    HMAP,
    TOTS,
    EOS, // finished, cleaning up
    DONE,
    ERROR // when event is aborted
};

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
    Tag,
    /**
     * @brief The integer tag of an internal event, which is used to identify the event.
     */
    IntTag,
    /**
     * @brief The quarter core column index.
     */
    CCol,
    /**
     * @brief The quarter core row index.
     */
    QRow,
    /**
     * @brief The hitmap of a quarter core.
     */
    Hitmap,
    /**
     * @brief The ToT value of a pixel.
     */
    ToT,
    /**
     * @brief The 2 status bits is_last and is_neighbour.
     */
    Ctrl
};

/**
 * @brief Defines a callback interface for outputting tokens (for e.g. printing/debugging).
 */
class TokenOutput {
public:
    /**
     * @brief Virtual destructor to allow proper cleanup of derived classes.
     */
    inline virtual ~TokenOutput() = default;
    /**
     * @brief Output a token of the specified type.
     * @param token The token.
     * @param N The number of bits the token has.
     * @param tt The type of the token.
     */
    inline virtual void token_out(uint64_t token, size_t N, TokenType tt) = 0;
};

}  // namespace itksw::pix::endec
