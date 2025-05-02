#pragma once

#include <cstdint>
#include <cstddef>
#include <concepts>

namespace itksw::itkpix::endec {

enum class FetchResult {
    Okay,
    EndOfStream,
    EndOfData
};

template<typename T>
concept DecStreamProvider = requires(T t, size_t n_bits, uint64_t* out, bool pad) {
    { t.peek(n_bits, out, pad) } -> std::same_as<bool>;
    { t.fetch(n_bits, out) } -> std::same_as<FetchResult>;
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
    virtual ~TokenOutput() = default;
    virtual void token_out(uint64_t val, size_t N, TokenType tt) = 0;
};

}
