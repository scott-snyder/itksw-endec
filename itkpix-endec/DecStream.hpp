#pragma once

#include <cstdint>
#include <cassert>
#include <array>

#include "itkpix-endec/ItkChip.hpp"
#include "itkpix-endec/interface/endec.hpp"

namespace itksw::itkpix::endec {

enum class FetchResult {
    Okay,
    EndOfStream,
    EndOfData
};

template<typename T>
concept DecStreamProvider = requires(T t, int n_bits, uint64_t* out, bool pad) {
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

template <DecStreamProvider TStreamProvider,
    itk::itkpix::endec::concepts::EventCallback TCallback>
class DecStream {
public:
    using EventCallback = TCallback;
    using Options = itk::itkpix::endec::Options;
    using EventError = itk::itkpix::endec::EventError;

    ~DecStream() = default;
    DecStream(Options opt, EventCallback& cb
        , TStreamProvider* source, DecCBType cb_behav_, bool print=false);

    void initialize();
    void finalize();

    inline bool decode_next();
    // decode until stream ends
    void decode_all();
    // decode until stream ends, but requires full stream to be present
    bool decode_full_stream(); 

    void set_source(TStreamProvider* source);

private:
    inline bool fetch_internal(int N_bits, uint64_t* out);
    inline bool peek_internal(int N_bits, uint64_t* out, bool pad=false);
    inline void token_out(uint64_t val, int N, TokenType tt);
    inline void throw_error(EventError::error_t code);
    inline void reset_state();

    inline bool decode_hitmap();
    inline bool decode_tots();
    
    Options opt_;
    EventCallback& cb_;
    TStreamProvider* source_;
    DecCBType cb_behav_;
    bool print_;

    DecState state_;
    bool internal_tag_;
    int cur_qcol_;
    int cur_qrow_;
    std::array<int, ItkChip::nCCol> last_q_row_;
    bool cur_is_last_;
    bool cur_is_neighbour_;
    uint32_t cur_hitmap_;
    int cur_hits_;
};

}

#include "DecStream.ipp"
