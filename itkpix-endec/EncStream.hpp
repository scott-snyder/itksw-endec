#pragma once

#include <cstdint>
#include <cassert>
#include <array>

#include "itkpix-endec/ItkChip.hpp"
#include "itkpix-endec/EncoderOptions.hpp"
#include "itkpix-endec/QCoreHitInclusive.hpp"
#include "itkpix-endec/interface/endec.hpp"

namespace itksw::itkpix::endec {

template <itk::itkpix::endec::concepts::StreamCallback TStreamCallback
    = itk::itkpix::endec::intf::StreamCallback> // make generic virtual interface default
class EncStream {
public:
    using OutputCallback = TStreamCallback;
    using Options = itk::itkpix::endec::Options;
    using OutputError = itk::itkpix::endec::OutputError;

    EncStream() = delete;
    ~EncStream() = default;
    EncStream(Options opt, OutputCallback& cb, bool enable_tag=true);

    void initialize();
    void finalize();

    void evt_init(uint8_t tag);
    void evt_next(uint8_t tag);
    void evt_done();

    void add_hit(uint16_t col, uint16_t row, uint16_t tot);
    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots);
    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot);

private:
    void reset_state();
    bool throw_error(uint8_t qcol, uint8_t qrow, OutputError::error_t code); // returns ABORT
    void add_hit_internal(uint16_t col, uint16_t row, uint16_t tot);
    void flush_current_qcore();
    bool flush_buffered_qcore(int new_qcol); // return success

    Options opt_;
    OutputCallback& cb_;
    bool enable_tag_; // custom setting to drop tag

    // Keep track of last qrow
    std::array<int, ItkChip::nCCol> last_q_row_{-1};
    int last_sent_qcol_{-1};
    // Keep track of the last built qcore, until it's clear
    // whether it's the last one
    bool buffered_valid_{false};
    QCoreHitInclusive buffered_qcore_;
    // Building the current qcore when add_hit is called
    // multiple times
    QCoreHitInclusive current_qcore_;
    bool current_qcore_valid_ = false;
};

}

#include "EncStream.ipp"
