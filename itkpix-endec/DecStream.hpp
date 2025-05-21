#pragma once

#include <cstdint>
#include <cassert>
#include <array>

#include "itkpix-endec/ItkChip.hpp"
#include "itkpix-endec/interface/endec.hpp"
#include "itkpix-endec/DecStreamDefs.hpp"

namespace itksw::itkpix::endec {

template <DecStreamProvider TStreamProvider,
    itk::itkpix::endec::concepts::EventCallback TCallback
        = itk::itkpix::endec::intf::EventCallback> // make generic virtual interface default
class DecStream {
public:
    using EventCallback = TCallback;
    using Options = itk::itkpix::endec::Options;
    using EventError = itk::itkpix::endec::EventError;

    ~DecStream() = default;
    DecStream(Options opt, EventCallback& cb
        , TStreamProvider* source, DecCBType cb_behav
        , TokenOutput* token_out=nullptr // null for no output
        );

    void initialize();
    void finalize();

    inline bool decode_next();
    // decode until stream ends
    void decode_all();

    // ----
    // This function was implemented to check the performance impact of keeping
    // track of the decoding state in this class, instead of
    // just writing logic to decode the tokens in the right order.
    // But it didn't seem to make much of a difference.
    // I don't want to leave the code in, so that there is only one
    // decoding logic to be debugged/extended.
    // Still, I don't want to throw away the code, so it's just commented.
    // Maybe it will be useful later.
    // ----
    // decode until stream ends, but requires full stream to be present
    // bool decode_full_stream(); 

    void set_source(TStreamProvider* source);

private:
    inline bool fetch_internal(size_t N_bits, uint64_t* out);
    inline bool peek_internal(size_t N_bits, uint64_t* out, bool pad=false);
    inline void token_out(uint64_t val, size_t N, TokenType tt);
    inline void throw_error(EventError::error_t code);
    inline void reset_state();

    inline bool decode_hitmap();
    inline bool decode_tots();
    
    Options opt_;
    EventCallback& cb_;
    TStreamProvider* source_;
    DecCBType cb_behav_;
    TokenOutput* token_out_;

    bool started_evt_; // has evt_next/evt_init been called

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
