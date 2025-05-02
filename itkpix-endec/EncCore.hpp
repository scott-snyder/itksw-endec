#pragma once

#include <cstdint>
#include <cassert>

#include "itkpix-endec/EncoderOptions.hpp"
#include "itkpix-endec/EncStream.hpp"
#include "itkpix-endec/interface/endec.hpp"

namespace itksw::itkpix::endec {

template<itk::itkpix::endec::concepts::OutputCallback TOutputCallback
    = itk::itkpix::endec::intf::OutputCallback> // make generic virtual interface default
class EncCore : itk::itkpix::endec::intf::StreamCallback {
public:
    using OutputCallback = TOutputCallback;
    using Options = itk::itkpix::endec::Options;
    using OutputError = itk::itkpix::endec::OutputError;

    ~EncCore() override = default;
    EncCore(Options opt, OutputCallback& cb, EncoderOptions enc_opt=EncoderOptions{});

    void initialize();
    void finalize();

    void evt_init(uint8_t tag);
    void evt_next(uint8_t tag);
    void evt_done();

    void add_hit(uint16_t col, uint16_t row, uint16_t tot);
    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots);
    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot);

private:
    // StreamCallback overrides
    void stream_init() override;
    void stream_done() override;
    void stream_bits(uint64_t bits, uint8_t num) override;
    uint8_t on_error(OutputError error) override;


    void clear_buffer();
    void flush_buffer();
    // Push a new token to the stream,
    // can also be larger than the current buffer
    // Token is aligned to LSB
    void push_token(uint64_t token, size_t bits);
    // Push some bits to the stream,
    // but do not overflow buffer
    // Token is aligned to LSB
    void push_partial(uint64_t token, size_t bits);

    inline int bits_left() {
        return 64 - buf_used_;
    }

    Options opt_;
    OutputCallback& cb_;
    EncoderOptions enc_opt_;
    int reserved_bits_;
    EncStream<itk::itkpix::endec::intf::StreamCallback> enc_stream_;

    uint64_t buf_;
    int buf_used_;
    bool es_{false};
    bool ns_{false};
};

}

#include "EncCore.ipp"
