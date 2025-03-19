#pragma once

#include <cstdint>
#include <cassert>
#include <array>

#include "itkpix-endec/DecoderOptions.hpp"
#include "itkpix-endec/ItkChip.hpp"
#include "itkpix-endec/interface/endec.hpp"

namespace itksw::itkpix::endec {

class DecStreamProvider {
public:
    virtual ~DecStreamProvider() = 0;
    virtual bool peek(int N_bits, uint64_t* out) = 0;
    virtual bool fetch(int N_bits, uint64_t* out) = 0;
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

class DecStream {
public:
    using EventCallback = itk::itkpix::endec::intf::EventCallback;
    using Options = itk::itkpix::endec::Options;
    using EventError = itk::itkpix::endec::EventError;

    ~DecStream() = default;
    DecStream(Options opt, EventCallback& cb
        , DecStreamProvider& source, DecCBType cb_behav_);

    void initialize();
    void finalize();

    bool decode_next();
    void decode_all(); // decode until stream ends

private:
    void throw_error(EventError::error_t code);
    void reset_state();

    Options opt_;
    EventCallback& cb_;
    DecStreamProvider& source_;
    DecCBType cb_behav_;

    DecState state_;
    int cur_qcol_;
    int cur_qrow_;
    std::array<int, ItkChip::nCCol> last_q_row_;
    bool cur_is_last_;
    bool cur_is_neighbour_;
    uint32_t cur_hitmap_;
    int cur_hits_;
};

}