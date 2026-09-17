// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <array>
#include <bit>
#include <cassert>
#include <cstdint>

#include "itksw/pix/defs/ItkChip.hpp"
#include "itksw/pix/endec/BinaryTree.hpp"
#include "itksw/pix/endec/DataFormat.hpp"
#include "itksw/pix/endec/DecStreamDefs.hpp"
#include "itksw/pix/endec/callbacks/DebugEventVoid.hpp"
#include "itksw/pix/endec/concepts/DebugEventCallback.hpp"
#include "itksw/pix/endec/concepts/EventCallback.hpp"
#include "itksw/pix/endec/intf/Options.hpp"

namespace itksw::pix::endec {

static constexpr int MAX_QCOL = defs::ItkChip::N_C_COL - 1;  // (0-based), TODO review, there are special codes
static constexpr int MAX_QROW = defs::ItkChip::N_Q_ROW - 1;  // (0-based)

/**
 * @brief Object for decoding the ITkPix bit-stream. Stream refers to the part of the event data which is
 * stored in the reserved 63 or 61 bits of an Aurora frame.
 *
 * To decode a **single** ITkPix stream, the calls to this object need to be done in a specific order:
 * 1. initialize()
 * 2. decode_all() / decode_next()
 * 3. finalize()
 * If you want to decode data containing multiple ITkPix streams, this process needs to be repeated (starting
 * from initialize() again)
 *
 * @tparam TStreamProvider The input callback type, from which the bits of the stream is retrieved.
 * @tparam TCallback The output callback type, to which the decoded information is given.
 */
template <DecStreamProvider TStreamProvider, concepts::EventCallback TCallback,
          concepts::DebugEventCallback TDebugEventCallback = DebugEventVoid>
class DecStream {
   public:
    using EventCallback = TCallback;
    using DebugCallback = TDebugEventCallback;

   private:
    /**
     * @brief Fetch a number of bits from the input, consuming them from the stream.
     *
     * @param n_bits The number of bits to be read.
     * @param out Pointer to which the bit value is written. The value is aligned to LSB, so f.e. reading the
     * bits '110' will lead to out = 0b0000....00110
     * @return true The requested amount of bits could be read.
     * @return false The requested amount of bits could not be read, because there is not enough data left.
     */
    bool fetch_internal(size_t n_bits, uint64_t* out) {
        assert(source_ != nullptr);
        return source_->fetch(n_bits, out);
    }

    /**
     * @brief Peek the stream for a number of bits. These bits are not consumed from the stream.
     *
     * @param n_bits The number of bits to be read.
     * @param out Pointer to which the bit value is written. The value is aligned to LSB, so f.e. reading the
     * bits '110' will lead to out = 0b0000....00110
     * @param pad If there are less bits available then request, succeed anyway and pad with '0's. (Required for
     * hitmap decoding)
     * @return true The operation was performed successfully
     * @return false The operation could not be performed, because there are not enough bits left in the input
     */
    bool peek_internal(size_t n_bits, uint64_t* out, bool pad = false) {
        assert(source_ != nullptr);
        return source_->peek(n_bits, out, pad);
    }

    /**
     * @brief Function for notifying that a token has been decoded from the stream
     *
     * @param val The token value
     * @param N The number of valid bits the token/value has
     * @param tt The type of the token that was decoded
     */
    void on_token(uint64_t val, size_t n, TokenType tt) {
        debug_cb_.on_token(val, n, tt, source_->get_position());
    }

    /**
     * @brief Helper function for calling the error callback.
     *
     * @param code Code of the error that has happened.
     */
    void throw_error(intf::EventErrorCode code, MemStreamState position) {
        intf::EventError error{.code = code, .qcol = (uint8_t)cur_qcol_, .qrow = (uint8_t)cur_qrow_};
        auto retval =
            cb_.on_error(error, ErrorContext{.stream = source_->get_context(), .position = position, .format = fmt_});
        if (retval == intf::ErrorRecoveryStrategy::DROP_EVENT) {
            if (started_evt_) {
                cb_.evt_done();
                started_evt_ = false;
            }
            state_ = DecState::ERROR;
        } else {
            // continue
        }
    }

    void throw_error(intf::EventErrorCode code) {
        throw_error(code, source_->get_position());
    }

    /**
     * @brief Reset the internal decoding state
     */
    void reset_state() {
        state_ = DecState::TAG;
        internal_tag_ = false;
        cur_qcol_ = 0;
        cur_qrow_ = 0;
        last_q_row_ = std::array<int, defs::ItkChip::N_C_COL>{-1};
        cur_is_last_ = true;
        cur_is_neighbour_ = false;
        cur_hitmap_ = 0;
        cur_hits_ = 0;
        started_evt_ = false;
    }

    /**
     * @brief Decode a hitmap from the stream
     *
     * @return true The hitmap could be decoded
     * @return false The hitmap could not be decoded
     */
    bool decode_hitmap() {
        uint64_t out;
        if (!peek_internal(30, &out, true)) return false;

        auto len = BinaryTreeLUT::decode(out, cur_hitmap_);
        if (!fetch_internal(len, &out)) {
            // can happen, because of peek_internal pad=true
            return false;  // NOLINT(readability-simplify-boolean-expr)
        }
        on_token(out, len, TokenType::HITMAP);
        cur_hits_ = std::popcount(static_cast<uint16_t>(cur_hitmap_));

        return true;
    }

    /**
     * @brief Decode ToT values from the stream (as many as expected from the current decoding state).
     * @param hitmap_only ToTs have been dropped, so consider only the hit/no hit information
     *
     * @return true The ToT values could be decoded
     * @return false The ToT values could not be decoded
     */
    bool decode_tots(bool hitmap_only) {
        uint64_t out;

        if (!hitmap_only) {
            if (!fetch_internal(cur_hits_ * 4, &out)) {
                return false;
            }
            on_token(out, 4 * cur_hits_, TokenType::TOT);
        }

        // If the qcol/qrow is out of range we should not
        // set the hits (can cause segvaults if you access hitmaps
        // in invalid positions).
        // The error has already been reported above (when reading qcol/qrow).
        if (cur_qcol_ <= MAX_QCOL && cur_qrow_ <= MAX_QROW) {
            if (cb_behav_ == DecCBType::HIT) {
                int hit_count = cur_hits_;
                uint16_t col_base = cur_qcol_ * defs::ItkChip::N_COL_IN_C_COL;
                uint16_t row_base = cur_qrow_ * defs::ItkChip::N_ROW_IN_Q_ROW;
                // Walk the set bits directly (tzcnt + blsr) instead of indexing a 2 MB position LUT.
                uint32_t remaining = cur_hitmap_ & 0xffff;
                while (remaining != 0) {
                    uint32_t bit = std::countr_zero(remaining);
                    remaining &= remaining - 1;  // clear lowest set bit
                    uint16_t col = col_base + static_cast<uint16_t>(bit & 7);
                    uint16_t row = row_base + static_cast<uint16_t>(bit >> 3);
                    hit_count--;

                    uint16_t tot = 0;  // Report 0 ToT when dropping ToTs
                    if (!hitmap_only) {
                        tot = ((out >> (hit_count * 4)) & 0xf);
                    }
                    cb_.add_hit(col, row, tot);
                }
            } else if (cb_behav_ == DecCBType::HITMAP_TOT) {
                // Unimplemented
                assert(false);
            } else if (cb_behav_ == DecCBType::QCORE_TOT) {
                // Unimplemented
                assert(false);
            } else {
                // Unknown option
            }
        }

        return true;
    }

    /**
     * @brief The decoding options used
     */
    DataFormat fmt_;

    /**
     * @brief The output callback
     */
    EventCallback& cb_;
    /**
     * @brief The input/source (in callback format).
     */
    TStreamProvider* source_;
    /**
     * @brief Selects which function is called in the output callback to report the hits.
     */
    DecCBType cb_behav_;
    /**
     * @brief The debug output callback.
     */
    DebugCallback& debug_cb_;

    /**
     * @brief Has evt_next/evt_init been called
     */
    bool started_evt_;

    /**
     * @brief The current decoding state
     */
    DecState state_;
    /**
     * @brief Are we decoding data from an internal tag right now? Meaning we are decoding the second or later
     * events of the ITkPix stream.
     */
    bool internal_tag_;
    /**
     * @brief The current quarter core column
     */
    int cur_qcol_;
    /**
     * @brief The current quarter core row
     */
    int cur_qrow_;
    /**
     * @brief The last quarter core row location processed, which needs to be kept track of individually for
     * each quarter core column. Or -1 in case the CCol has not been visited yet.
     */
    std::array<int, defs::ItkChip::N_C_COL> last_q_row_;
    /**
     * @brief Is the is_last bit set for the current data?
     */
    bool cur_is_last_;
    /**
     * @brief Is the is_neighbour bit set for the current data?
     */
    bool cur_is_neighbour_;
    /**
     * @brief The current hitmap to be used for decoding ToTs
     */
    uint32_t cur_hitmap_;
    /**
     * @brief The number of hits to be decoded still.
     */
    int cur_hits_;

   public:
    /**
     * @brief Destroy the DecStream object
     */
    ~DecStream() = default;

    /**
     * @brief Construct a new DecStream object.
     *
     * @param fmt The ITkPix data format to be used in the decoding
     * @param cb The output callback object to which the result is given
     * @param source The input callback object supplying the data
     * @param cb_behav Selects the function that is called in the output callback. See DecCBType for more
     * information.
     * @param debug_cb A callback for retrieving the decoded tokens.
     */
    DecStream(DataFormat fmt, EventCallback& cb, TStreamProvider* source, DecCBType cb_behav, DebugCallback& debug_cb)
        : fmt_(fmt), cb_(cb), source_(source), cb_behav_(cb_behav), debug_cb_(debug_cb) {
        reset_state();
        if (source_ != nullptr) {
            debug_cb_.on_decode_begin(source_->get_context());
        }
    }

    /**
     * @brief Initialize the stream decoder. This will reset the internal decoding state.
     */
    void initialize() {
        reset_state();
    }

    /**
     * @brief Finalize the stream decoder. This will perform a check if the data is complete.
     */
    void finalize() {
        // If we're still in the process of decoding some data,
        // we need to check if that's a proper place to be ending
        // and also end the event which has been started (evt_done)
        if (started_evt_) {
            // Check validity
            bool valid_end_state = false;
            if (fmt_.options.en_eos) {
                valid_end_state = (state_ == DecState::EOS);
            } else {
                // Without EOS marker, we might be still reading
                // the unfinished 6 0's, which would happen in COL1/COL2
                valid_end_state = (state_ == DecState::EOS || state_ == DecState::COL1 || state_ == DecState::COL2);
            }
            if (!valid_end_state) {
                throw_error(intf::EventErrorCode::TRUNCATED_STREAM);
            }

            cb_.evt_done();
        }

        started_evt_ = false;
        debug_cb_.on_decode_end();
    }

    /**
     * @brief Decode a single token of the stream.
     *
     * @return true The stream contained a single token, which was successfully decoded
     * @return false There was no decoding done to the stream, because there is no more input data or the
     * decoding already reached end of stream state.
     */
    bool decode_next() {  // NOLINT(readability-function-cognitive-complexity)
        bool did_work = true;
        std::optional<intf::EventErrorCode> maybe_error;  // for EOS
        uint64_t out;                                     // output variable

        switch (state_) {
            case DecState::TAG:
                did_work = fetch_internal(8, &out);
                if (did_work) {
                    if (internal_tag_) {
                        cb_.evt_next(out & 0xff);
                        started_evt_ = true;
                        on_token(0b111 << 8 | out, 11, TokenType::INT_TAG);
                    } else {
                        cb_.evt_init(out & 0xff);
                        started_evt_ = true;
                        on_token(out, 8, TokenType::TAG);
                    }
                    state_ = DecState::COL1;
                }
                break;

            case DecState::COL1:
                if (!cur_is_last_) {  // skip reading col
                    did_work = true;
                    // cur_qcol_ stays the same
                    state_ = DecState::CTRL_BITS;
                } else {
                    did_work = fetch_internal(3, &out);
                    if (did_work) {
                        if (out == 0b111) {
                            reset_state();  // reset hit information
                            internal_tag_ = true;
                            cb_.evt_done();  // finish old event
                            started_evt_ = false;
                            state_ = DecState::TAG;
                        } else {
                            cur_qcol_ = out << 3;
                            state_ = DecState::COL2;
                        }
                    }
                }
                break;

            case DecState::COL2:
                did_work = fetch_internal(3, &out);
                if (did_work) {
                    cur_qcol_ |= out;
                    if (cur_qcol_ == 0) {
                        state_ = DecState::EOS;
                    } else {
                        cur_qcol_--;  // move to 0-based
                        on_token(cur_qcol_, 6, TokenType::C_COL);
                        if (cur_qcol_ > MAX_QCOL) {
                            throw_error(intf::EventErrorCode::QCOL_RANGE_ERROR);
                            // we might continue decoding
                            // to not get nasty out of bound bugs we need to make sure
                            // to put this to a good value, but which one to take?
                            // for now just 0
                            cur_qcol_ = 0;
                        }
                        state_ = DecState::CTRL_BITS;
                    }
                }
                break;

            case DecState::CTRL_BITS:
                did_work = fetch_internal(2, &out);
                if (did_work) {
                    on_token(out, 2, TokenType::CTRL);
                    cur_is_last_ = (out & 0b10) != 0;
                    cur_is_neighbour_ = (out & 0b01) != 0;
                    state_ = DecState::ROW;
                }
                break;

            case DecState::ROW:
                if (cur_is_neighbour_) {
                    int last = last_q_row_[cur_qcol_];
                    if (last < 0) {
                        throw_error(intf::EventErrorCode::QROW_ORDER_ERROR);
                        last = 0;  // try with 0
                    }
                    cur_qrow_ = last + 1;
                    last_q_row_[cur_qcol_]++;
                    state_ = DecState::HMAP;
                    did_work = true;
                } else {
                    did_work = fetch_internal(8, &out);
                    if (did_work) {
                        if (out > MAX_QROW) {
                            throw_error(intf::EventErrorCode::QROW_RANGE_ERROR);
                        }
                        on_token(out, 8, TokenType::Q_ROW);
                        cur_qrow_ = out;
                        last_q_row_[cur_qcol_] = cur_qrow_;
                        state_ = DecState::HMAP;
                    }
                }
                break;

            case DecState::HMAP:
                did_work = decode_hitmap();
                if (did_work) {
                    if (fmt_.options.drop_tot) {
                        bool tot_success = decode_tots(true);
                        // when dropping ToTs there is no read that can fail,
                        // so decode_tots should always succeed
                        assert(tot_success);

                        state_ = DecState::COL1;
                    } else {
                        state_ = DecState::TOTS;
                    }
                }
                break;

            case DecState::TOTS:
                did_work = decode_tots(false);
                if (did_work) {
                    state_ = DecState::COL1;
                }
                break;

            case DecState::EOS:
                maybe_error = source_->reached_eos();
                if (maybe_error.has_value()) {
                    throw_error(maybe_error.value());
                }
                cb_.evt_done();
                started_evt_ = false;

                state_ = DecState::DONE;

                did_work = false;
                break;

            case DecState::DONE:
            case DecState::ERROR:
                did_work = false;
                break;
        }

        // std::cout << "New state: " << to_string(state_) << std::endl;

        return did_work;
    }

    /**
     * @brief Decode all available tokens until the end of the stream
     */
    void decode_all() {
        while (decode_next()) {
        }
    }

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
    // bool DecStream<TStreamProvider, TCallback>::decode_full_stream() {
    //     uint64_t out;

    //     // Read the initial tag
    //     if (!fetch_internal(8, &out)) return false;
    //     token_out(out, 8, TokenType::TAG);
    //     cb_.evt_init(out);

    //     while (true) { // Col stream
    //         // Read new column
    //         read_column:

    //         // Peek column of 11 bits, because it may be an actual column (6 bits)
    //         // or an int tag (11 bits)
    //         if (!peek_internal(11, &out, true)) return false;
    //         if ((out >> 5) == 0) break; // EOS
    //         if ((out >> 8) == 0b111) { // Int tag
    //             // Still need to fetch the 11 bits of int tag
    //             // TODO: maybe it's faster to write a "advance" function,
    //             // which does not return the value, since out is not used in this case.
    //             if (!fetch_internal(11, &out)) return false;

    //             reset_state();
    //             cb_.evt_done();
    //             cb_.evt_next(out & 0xff);
    //             token_out(out, 11, TokenType::INT_TAG);

    //             goto read_column; // yes I know, very naughty
    //         }
    //         else {
    //             // Fetch the 8 bits of the column
    //             if (!fetch_internal(6, &out)) return false;
    //             token_out(out, 6, TokenType::C_COL);
    //             cur_qcol_ = out - 1;
    //         }

    //         while (true) { // Row stream
    //             if (!fetch_internal(2, &out)) return false;
    //             cur_is_last_ = ((out >> 1) != 0);
    //             cur_is_neighbour_ = ((out & 1) != 0);
    //             token_out(out, 2, TokenType::CTRL);

    //             if (cur_is_neighbour_) { // Skip reading row
    //                 int last = last_q_row_[cur_qcol_];
    //                 if (last < 0) {
    //                     throw_error(intf::EventErrorCode::QROW_ORDER_ERROR);
    //                     last = 0; // try with 0
    //                 }
    //                 cur_qrow_ = last + 1;
    //                 last_q_row_[cur_qcol_] ++;
    //             }
    //             else { // Read row
    //                 if (!fetch_internal(8, &out)) return false;
    //                 if (out > MAX_QROW) {
    //                     throw_error(intf::EventErrorCode::QROW_RANGE_ERROR);
    //                 }
    //                 token_out(out, 8, TokenType::Q_ROW);
    //                 cur_qrow_ = out;
    //                 last_q_row_[cur_qcol_] = cur_qrow_;
    //             }

    //             if (!decode_hitmap()) return false;
    //             if (!decode_tots()) return false;

    //             if (cur_is_last_) {
    //                 break;
    //             }
    //         }
    //     }

    //     cb_.evt_done();
    //     return true;
    // }

    /**
     * @brief Change the input source of the decoder object
     *
     * @param source The new input provider
     */
    void set_source(TStreamProvider* source) {
        if (source_ != nullptr) {
            debug_cb_.on_decode_end();
        }
        source_ = source;
        if (source_ != nullptr) {
            debug_cb_.on_decode_begin(source_->get_context());
        }
    }
};

}  // namespace itksw::pix::endec
