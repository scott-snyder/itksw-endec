#include "itkpix-endec/EncCore.hpp"
#include "itkpix-endec/utils.hpp"

#include "itkpix-endec/interface/endec.hpp"

#include <iostream>
#include <cassert>

namespace itksw::itkpix::endec {

template<itk::itkpix::endec::concepts::OutputCallback TOutputCallback>
EncCore<TOutputCallback>::EncCore
    ( Options opt
    , TOutputCallback& cb
    , EncoderOptions enc_opt )
    : opt_(opt), cb_(cb), enc_opt_{enc_opt}
    , reserved_bits_(reserved_bits(opt))
    , enc_stream_(opt, *this, enc_opt.enable_tag)
    {
    // Check for unimplemented options
    assert(opt.en_l1id == false);
    assert(opt.en_bcid == false);
    assert(opt.en_crc == false);
    assert(opt.drop_tot == false);
    assert(opt.raw_hitmap == false);
}

// Interface methods

template<itk::itkpix::endec::concepts::OutputCallback TOutputCallback>
void EncCore<TOutputCallback>::initialize() {
    es_ = false;
    ns_ = false;
    clear_buffer();
    cb_.out_init();
    enc_stream_.initialize();
}

template<itk::itkpix::endec::concepts::OutputCallback TOutputCallback>
void EncCore<TOutputCallback>::finalize() {
    enc_stream_.finalize();
    // std::cout << "Remaining buffer: " << std::hex << buf_ << std::dec << std::endl;
    bool needs_filler = bits_left() < 6 && !opt_.en_eos;
    flush_buffer();
    // Add filler frame
    if (needs_filler) {
        flush_buffer();
    }
    cb_.out_done();
}

template<itk::itkpix::endec::concepts::OutputCallback TOutputCallback>
void EncCore<TOutputCallback>::evt_init(uint8_t tag) {
    enc_stream_.evt_init(tag);    
}

template<itk::itkpix::endec::concepts::OutputCallback TOutputCallback>
void EncCore<TOutputCallback>::evt_next(uint8_t tag) {
    enc_stream_.evt_next(tag);
}

template<itk::itkpix::endec::concepts::OutputCallback TOutputCallback>
void EncCore<TOutputCallback>::evt_done() {
    enc_stream_.evt_done();
}

template<itk::itkpix::endec::concepts::OutputCallback TOutputCallback>
void EncCore<TOutputCallback>::add_hit(uint16_t col, uint16_t row, uint16_t tot) {
    enc_stream_.add_hit(col, row, tot);
}

template<itk::itkpix::endec::concepts::OutputCallback TOutputCallback>
void EncCore<TOutputCallback>::add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) {
    enc_stream_.add_hmap(qcol, qrow, hmap, tots);
}

template<itk::itkpix::endec::concepts::OutputCallback TOutputCallback>
void EncCore<TOutputCallback>::add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) {
    enc_stream_.add_qcore(qcol, qrow, qtot);
}

// Private

template<itk::itkpix::endec::concepts::OutputCallback TOutputCallback>
void EncCore<TOutputCallback>::stream_init() {
    ns_ = true; // cleared when next frame is finished
}

template<itk::itkpix::endec::concepts::OutputCallback TOutputCallback>
void EncCore<TOutputCallback>::stream_done() {
    es_ = true; // cleared when next frame is finished
}

template<itk::itkpix::endec::concepts::OutputCallback TOutputCallback>
void EncCore<TOutputCallback>::stream_bits(uint64_t bits, uint8_t num) {
    // std::cout << "EncCore> ";
    // for (int i = num-1; i >= 0; i--) {
    //     std::cout << ((bits >> i) & 1);
    // }
    // std::cout << " [" << std::hex << bits << std::dec << "] " << std::endl;
    // std::cout << "\t\t" << std::hex << buf_ << std::dec << std::endl;
    push_token(bits, num);
}

template<itk::itkpix::endec::concepts::OutputCallback TOutputCallback>
uint8_t EncCore<TOutputCallback>::on_error(OutputError error) {
    return cb_.on_error(error);
}

// Buffer related stuff

template<itk::itkpix::endec::concepts::OutputCallback TOutputCallback>
void EncCore<TOutputCallback>::clear_buffer() {
    buf_ = 0;
    buf_used_ = reserved_bits_;
}

template<itk::itkpix::endec::concepts::OutputCallback TOutputCallback>
void EncCore<TOutputCallback>::push_token(uint64_t token, size_t bits) {
    while (bits > bits_left()) {
        int left = bits_left();
        uint64_t partial = (token & (mask(left) << (bits-left))) >> (bits-left);
        push_partial(partial, left);
        bits -= left;
        token = token & mask(bits); // remove sent bits
    }
    push_partial(token, bits);
}

template<itk::itkpix::endec::concepts::OutputCallback TOutputCallback>
void EncCore<TOutputCallback>::push_partial(uint64_t token, size_t bits) {
    int shift = bits_left() - bits;
    assert(shift >= 0);
    buf_ = buf_ | (token << shift);
    assert((buf_ >> (64-reserved_bits_)) == 0);
    buf_used_ += bits;
    if (bits_left() == 0) {
        flush_buffer();
    }
}

template<itk::itkpix::endec::concepts::OutputCallback TOutputCallback>
void EncCore<TOutputCallback>::flush_buffer() {
    // Build header
    int header_size = 0;
    uint64_t header = 0;
    if (opt_.en_eos) {
        header_size += 1;
        if (enc_opt_.rd53b_not_rd53c) { // Use NS, not ES
            header |= (ns_ ? 1UL : 0UL) << 63;
        }
        else {
            header |= (es_ ? 1UL : 0UL) << 63;
        }
    }
    es_ = false;
    ns_ = false;
    if (opt_.en_chip_id) {
        header |= enc_opt_.chip_id << (64 - 2 - header_size);
    }

    cb_.out_data(header | buf_);
    clear_buffer();
}

static_assert(itk::itkpix::endec::concepts::EncCore
    <EncCore<itk::itkpix::endec::intf::OutputCallback>>);

} 
