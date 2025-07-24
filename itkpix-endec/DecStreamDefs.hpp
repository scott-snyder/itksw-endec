#pragma once

#include "itkpix-endec/interface/endec.hpp"

#include <cstdint>
#include <cstddef>
#include <concepts>
#include <optional>

namespace itksw::itkpix::endec {

enum class FetchResult {
    Okay,
    EndOfStream,
    EndOfData
};

template<typename T>
concept DecStreamProvider = requires(T t, size_t n_bits, uint64_t* out, bool pad) {
    // Read the next n_bits bits from the stream, without
    // advancing the read pointer.
    // If pad is true, fill missing bits with 0's
    // Returns, whether the operation was successful:
    // If pad=false: no success if reached end of data
    // If pad=true: always success
    { t.peek(n_bits, out, pad) } -> std::same_as<bool>;
    // Read the next n_bits bits from the stream,
    // advancing the read pointer.
    // Returns FetchResult, indicating the success.
    // Only if FetchResult is Okay the read pointer will be advanced.
    // If FetchResult is EoS/EoD, the result should not be used.
    { t.fetch(n_bits, out) } -> std::same_as<FetchResult>;
    // signal EOS to bit source, to e.g. skip the remaining 0's of the frame
    { t.reached_eos() } -> std::same_as<std::optional<itk::itkpix::endec::EventError::error_t>>;
};

enum class DecState {
    TAG,
    COL1, // first 3 bit of col, indicating int_tag
    COL2,
    CTRL_BITS,
    ROW,
    HMAP,
    TOTS,
    EOS // finished
};

enum class DecCBType {
    HIT,
    HITMAP_TOT,
    QCORE_TOT,
    IGNORE
};

enum class TokenType {
    Tag,
    IntTag,
    CCol,
    QRow,
    Hitmap,
    ToT,
    Ctrl
};

class TokenOutput {
  public:
    inline virtual ~TokenOutput() = default;
    inline virtual void token_out(uint64_t val, size_t N, TokenType tt) = 0;
};

}
