// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cassert>
#include <cstdint>

#include "itksw/pix/endec/EncStream.hpp"
#include "itksw/pix/endec/EncoderOptions.hpp"
#include "itksw/pix/endec/intf/Options.hpp"

namespace itksw::pix::endec {

/**
 * @brief Class for encoding ITkPix frames from hit data.
 *
 * The calls to this function to encode one stream need to be given in a fixed order:
 * 1. initialize()
 * 2. For each event in the stream:
 * 2.1 evt_init(uint8_t tag) for first event OR evt_next(uint8_t tag) for internal events
 * 2.2 add_hit(), add_hmap() or add_qcore()
 * 2.3 evt_done()
 * 3. finalize()
 *
 * The hits need to be given in a way that doesn't violate the ITkPix protocol,
 * meaning they need to be in ascending QRow order for each QColumn individually.
 *
 * @tparam TOutputCallback The output callback to which the encoded frames are passed.
 */
template <concepts::OutputCallback TOutputCallback = intf::OutputCallback>  // make generic virtual interface default
class EncCore : intf::StreamCallback {
   public:
    using OutputCallback = TOutputCallback;

    /**
     * @brief Destroy the EncCore object
     */
    ~EncCore() override = default;

    /**
     * @brief Construct a new EncCore object
     * @param opt The ITkPix options used for encoding the data
     * @param cb The callback to which the result is written
     * @param enc_opt Other encoding-related options not present in the normal chip options
     */
    EncCore(intf::Options opt, OutputCallback& cb, EncoderOptions enc_opt = EncoderOptions{})
        : opt_(opt),
          cb_(cb),
          enc_opt_{enc_opt},
          reserved_bits_(reserved_bits(opt)),
          enc_stream_(opt, *this),
          buf_(0),
          buf_used_(0) {
        // Check for unimplemented options
        assert(!opt.en_l1id);
        assert(!opt.en_bcid);
        assert(!opt.en_crc);
    }

    /**
     * @brief Initialize the encoder
     */
    void initialize() {
        es_ = false;
        ns_ = false;
        clear_buffer();
        cb_.out_init();
        enc_stream_.initialize();
    }

    /**
     * @brief Finalize the encoder (flushing all buffers).
     */
    void finalize() {
        enc_stream_.finalize();
        // std::cout << "Remaining buffer: " << std::hex << buf_ << std::dec << std::endl;
        flush_buffer(true);
        cb_.out_done();
    }

    /**
     * @brief Start the event with the given tag.
     * @param tag The tag used to identify the event.
     */
    void evt_init(uint8_t tag) {
        enc_stream_.evt_init(tag);
    }

    /**
     * @brief Start an internal event with the given tag.
     * @param tag The tag used to identify the event.
     */
    void evt_next(uint8_t tag) {
        enc_stream_.evt_next(tag);
    }

    /**
     * @brief End the event.
     */
    void evt_done() {
        enc_stream_.evt_done();
    }

    /**
     * @brief Add a hit to the current event.
     * @param col Pixel column
     * @param row Pixel row
     * @param tot Pixel tot
     */
    void add_hit(uint16_t col, uint16_t row, uint16_t tot) {
        enc_stream_.add_hit(col, row, tot);
    }

    /**
     * @brief Add a fully-built, non-empty quarter core directly to the current event.
     *
     * Bypasses the per-hit coordinate conversion and accumulation of add_hit(). Quarter cores must
     * be supplied in ascending quarter-core order (qcol major, qrow minor).
     *
     * @param qcol The quarter core column
     * @param qrow The quarter core row
     * @param hitmap The 16-bit hitmap of the quarter core (must be non-zero)
     * @param qtot The packed 16x4-bit ToTs (empty pixels marked 0xf)
     */
    void add_complete_qcore(uint16_t qcol, uint16_t qrow, uint16_t hitmap, uint64_t qtot) {
        enc_stream_.add_complete_qcore(qcol, qrow, hitmap, qtot);
    }

    /**
     * @brief Add hits for a quarter core based on a hitmap
     * @param qcol The quarter core column
     * @param qrow The quarter core row
     * @param hmap The hitmap of the quarter core (16 pixels = 16 bits)
     * @param tots The ToTs of the quarter core. Exactly the ones whose bits are 1 in the hitmap are considered
     * (even if their value is 0xf/empty).
     */
    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) {
        enc_stream_.add_hmap(qcol, qrow, hmap, tots);
    }

    /**
     * @brief Add hits for a quarter core based on the QToT.
     *
     * @param qcol The quarter core column
     * @param qrow The quarter core row
     * @param qtot The ToTs of the quarter core. Only the non-empty (non-0xf) ToTs are added to the stream.
     */
    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) {
        enc_stream_.add_qcore(qcol, qrow, qtot);
    }

   private:
    // StreamCallback overrides

    /**
     * @brief Init. callback of the internal EncStream.
     */
    void stream_init() override {
        ns_ = true;  // cleared when next frame is finished
    }

    /**
     * @brief End callback of the internal EncStream.
     */
    void stream_done() override {
        es_ = true;  // cleared when next frame is finished
    }

    /**
     * @brief Output callback of the internal EncStream.
     */
    void stream_bits(uint64_t bits, uint8_t num) override {
        // std::cout << "EncCore> ";
        // for (int i = num-1; i >= 0; i--) {
        //     std::cout << ((bits >> i) & 1);
        // }
        // std::cout << " [" << std::hex << bits << std::dec << "] " << std::endl;
        // std::cout << "\t\t" << std::hex << buf_ << std::dec << std::endl;
        push_token(bits, num);
    }

    /**
     * @brief Error callback of the internal EncStream.
     */
    intf::ErrorRecoveryStrategy on_error(intf::OutputError error) override {
        return cb_.on_error(error);
    }

    /**
     * @brief Empty the buffer used for building a frame
     */
    void clear_buffer() {
        buf_ = 0;
        buf_used_ = reserved_bits_;
    }

    /**
     * @brief Write what is in the frame buffer to the output
     * @param finalize True if this is the final flush of the stream.
     */
    void flush_buffer(bool finalize) {  // NOLINT(misc-no-recursion)
        bool needs_filler = finalize && bits_left() < 6 && opt_.en_eos;

        // Build header
        uint64_t header = 0;
        if (enc_opt_.chip_type == defs::ChipType::RD53B) {  // Use NS, not ES
            header |= (ns_ ? 1UL : 0UL) << 63;
        } else {
            header |= (es_ && !needs_filler ? 1UL : 0UL) << 63;
        }
        if (!needs_filler) {
            es_ = false;
        }
        ns_ = false;
        if (opt_.en_chip_id) {
            header |= (static_cast<uint64_t>(enc_opt_.chip_id) << 61);
        }

        cb_.out_data(header | buf_);
        clear_buffer();

        // Add filler frame
        if (needs_filler) {
            flush_buffer(false);
        }
    }

    /**
     * @brief Push a new token to the stream, which can also be larger than the current buffer
     * @param token The token, aligned to LSB
     * @param bits The number of bits the token has
     */
    void push_token(uint64_t token, size_t bits) {
        while (bits > bits_left()) {
            int left = bits_left();
            uint64_t partial = (token & (defs::mask(left) << (bits - left))) >> (bits - left);
            push_partial(partial, left);
            bits -= left;
            token = token & defs::mask(bits);  // remove sent bits
        }
        push_partial(token, bits);
    }

    /**
     * @brief Push a new token to the stream, which is not allowed to be larger than space left in buffer.
     * @param token The token, aligned to LSB
     * @param bits The number of bits the token has
     */
    void push_partial(uint64_t token, size_t bits) {
        int shift = bits_left() - bits;
        assert(shift >= 0);
        buf_ = buf_ | (token << shift);
        assert((buf_ >> (64 - reserved_bits_)) == 0);
        buf_used_ += bits;
        if (bits_left() == 0) {
            flush_buffer(false);
        }
    }

    /**
     * @brief The number of bits left in buffer
     */
    int bits_left() {
        return 64 - buf_used_;
    }

    /**
     * @brief The ITkPix options used for encoding.
     */
    intf::Options opt_;
    /**
     * @brief The output callback.
     */
    OutputCallback& cb_;
    /**
     * @brief The encoding-specific options.
     */
    EncoderOptions enc_opt_;
    /**
     * @brief Stores how many bits are reserved in the output frame (1 or 3)
     */
    int reserved_bits_;
    /**
     * @brief The EncStream object encoding the bitstream.
     */
    EncStream<intf::StreamCallback> enc_stream_;

    /**
     * @brief A buffer holding the current ITkPix frame while it is being built.
     */
    uint64_t buf_;
    /**
     * @brief Number of used bits within current buffer/frame.
     */
    int buf_used_;
    /**
     * @brief Is the current frame the end of a stream?
     */
    bool es_{false};
    /**
     * @brief Is the current frame the start of a stream?
     */
    bool ns_{false};
};

static_assert(concepts::EncCore<EncCore<intf::OutputCallback>>);

}  // namespace itksw::pix::endec
