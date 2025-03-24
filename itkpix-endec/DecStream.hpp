#pragma once

#include <cstdint>
#include <cassert>
#include <array>

#include "itkpix-endec/DecoderOptions.hpp"
#include "itkpix-endec/ItkChip.hpp"
#include "itkpix-endec/interface/endec.hpp"

namespace itksw::itkpix::endec {

enum class FetchResult {
    Okay,
    HeaderChanged,
    OutOfData
};

class DecStreamProvider {
public:
    virtual ~DecStreamProvider() = default;
    virtual bool peek(int N_bits, uint64_t* out, bool pad=false) = 0;
    virtual FetchResult fetch(int N_bits, uint64_t* out) = 0;
    virtual uint64_t get_cur_header() = 0;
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

class DecStream {
public:
    using EventCallback = itk::itkpix::endec::intf::EventCallback;
    using Options = itk::itkpix::endec::Options;
    using EventError = itk::itkpix::endec::EventError;

    ~DecStream() = default;
    DecStream(Options opt, EventCallback& cb
        , DecStreamProvider* source, DecCBType cb_behav_, bool print=false);

    void initialize();
    void finalize();

    bool decode_next();
    void decode_all(); // decode until stream ends

    void set_source(DecStreamProvider* source);

private:
    bool fetch_internal(int N_bits, uint64_t* out);
    bool peek_internal(int N_bits, uint64_t* out, bool pad=false);
    void token_out(uint64_t val, int N, TokenType tt);
    void throw_error(EventError::error_t code);
    void reset_state();

    Options opt_;
    EventCallback& cb_;
    DecStreamProvider* source_;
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