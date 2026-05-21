#include <cassert>

#include "itksw/pix/endec/BinaryTree.hpp"
#include "itksw/pix/endec/DecStream.hpp"

namespace itksw::pix::endec {

static constexpr int MAX_QCOL = ItkChip::nCCol - 1;  // (0-based), TODO review, there are special codes
static constexpr int MAX_QROW = ItkChip::nQRow - 1;  // (0-based)

template <DecStreamProvider TStreamProvider, concepts::EventCallback TCallback>
DecStream<TStreamProvider, TCallback>::DecStream(intf::Options opt, EventCallback& cb,
                                                 TStreamProvider* source, DecCBType cb_behav,
                                                 TokenOutput* token_out)
    : opt_(opt), cb_(cb), source_(source), cb_behav_(cb_behav), token_out_(token_out) {
    reset_state();
}

template <DecStreamProvider TStreamProvider, concepts::EventCallback TCallback>
void DecStream<TStreamProvider, TCallback>::initialize() {
    reset_state();
}

template <DecStreamProvider TStreamProvider, concepts::EventCallback TCallback>
void DecStream<TStreamProvider, TCallback>::finalize() {
    // If we're still in the process of decoding some data,
    // we need to check if that's a proper place to be ending
    // and also end the event which has been started (evt_done)
    if (started_evt_) {
        // Check validity
        bool valid_end_state = false;
        if (opt_.en_eos) {
            valid_end_state = (state_ == DecState::EOS);
        }
        else {
            // Without EOS marker, we might be still reading
            // the unfinished 6 0's, which would happen in COL1/COL2
            valid_end_state =
                (state_ == DecState::EOS
                 || state_ == DecState::COL1
                 || state_ == DecState::COL2);
        }
        if (!valid_end_state) {
            throw_error(intf::EventError::TRUNCATED_STREAM);
        }

        cb_.evt_done();
    }
  
    started_evt_ = false;
}

template <DecStreamProvider TStreamProvider, concepts::EventCallback TCallback>
inline void DecStream<TStreamProvider, TCallback>::throw_error(intf::EventError::error_t code) {
    intf::EventError error{.code = code, .qcol = (uint8_t)cur_qcol_, .qrow = (uint8_t)cur_qrow_};
    int retval = cb_.on_error(error);
    if (retval == 1) {
        if (started_evt_) {
            cb_.evt_done();
            started_evt_ = false;
        }
        state_ = DecState::ERROR;
    } else {
        // continue
    }
}

template <DecStreamProvider TStreamProvider, concepts::EventCallback TCallback>
inline bool DecStream<TStreamProvider, TCallback>::decode_next() {
    bool did_work = true;
    std::optional<intf::EventError::error_t> maybe_error; // for EOS
    uint64_t out;  // output variable

    switch (state_) {
    case DecState::TAG:
        did_work = fetch_internal(8, &out);
        if (did_work) {
            if (internal_tag_) {
                cb_.evt_next(out & 0xff);
                started_evt_ = true;
                token_out(0b111 << 8 | out, 11, TokenType::IntTag);
            } else {
                cb_.evt_init(out & 0xff);
                started_evt_ = true;
                token_out(out, 8, TokenType::Tag);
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
                token_out(cur_qcol_, 6, TokenType::CCol);
                if (cur_qcol_ > MAX_QCOL) {
                    throw_error(intf::EventError::QCOL_RANGE_ERROR);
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
            token_out(out, 2, TokenType::Ctrl);
            cur_is_last_ = (out & 0b10) != 0;
            cur_is_neighbour_ = (out & 0b01) != 0;
            state_ = DecState::ROW;
        }
        break;

    case DecState::ROW:
        if (cur_is_neighbour_) {
            int last = last_q_row_[cur_qcol_];
            if (last < 0) {
                throw_error(intf::EventError::QROW_ORDER_ERROR);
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
                    throw_error(intf::EventError::QROW_RANGE_ERROR);
                }
                token_out(out, 8, TokenType::QRow);
                cur_qrow_ = out;
                last_q_row_[cur_qcol_] = cur_qrow_;
                state_ = DecState::HMAP;
            }
        }
        break;

    case DecState::HMAP:
        did_work = decode_hitmap();
        if (did_work) {
            if (opt_.drop_tot) {
                bool tot_success = decode_tots(true);
                // when dropping ToTs there is no read that can fail,
                // so decode_tots should always succeed
                assert(tot_success);

                state_ = DecState::COL1;
            }
            else {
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

    // std::cout << "New state: " << dec_state_to_string(state_) << std::endl;

    return did_work;
}

template <DecStreamProvider TStreamProvider, concepts::EventCallback TCallback>
inline bool DecStream<TStreamProvider, TCallback>::decode_hitmap() {
    uint64_t out;
    if (!peek_internal(30, &out, true)) return false;

    auto len = BinaryTreeLUT::decode(out, cur_hitmap_);
    if (!fetch_internal(len, &out)) {
        // can happen, because of peek_internal pad=true
        return false;
    }
    token_out(out, len, TokenType::Hitmap);
    cur_hits_ = BinaryTreeLUT::hit_lut_length[cur_hitmap_];

    return true;
}

template <DecStreamProvider TStreamProvider, concepts::EventCallback TCallback>
inline bool DecStream<TStreamProvider, TCallback>::decode_tots(bool hitmap_only) {
    uint64_t out;

    if (!hitmap_only) {
        if (!fetch_internal(cur_hits_ * 4, &out)) {
            return false;
        }
        token_out(out, 4 * cur_hits_, TokenType::ToT);
    }

    // If the qcol/qrow is out of range we should not
    // set the hits (can cause segvaults if you access hitmaps
    // in invalid positions).
    // The error has already been reported above (when reading qcol/qrow).
    if (cur_qcol_ <= MAX_QCOL && cur_qrow_ <= MAX_QROW) {
        if (cb_behav_ == DecCBType::HIT) {
            int hit_count = cur_hits_;
            auto h = BinaryTreeLUT::hit_lut[cur_hitmap_];
            uint16_t col_base = cur_qcol_ * ItkChip::nColInCCol;
            uint16_t row_base = cur_qrow_ * ItkChip::nRowInQRow;
            for (int i = 0; i < cur_hits_; ++i) {
                uint16_t col = col_base + uint16_t(h[i].first);
                uint16_t row = row_base + uint16_t(h[i].second);
                hit_count--;

                uint16_t tot = 0; // Report 0 ToT when dropping ToTs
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

template <DecStreamProvider TStreamProvider, concepts::EventCallback TCallback>
void DecStream<TStreamProvider, TCallback>::decode_all() {
    while (decode_next()) {
    }
}

// ---- FOR COMMENT SEE HEADER
// Reimplementation of the above/decode_next, but without saving
// the state. Loosing the ability to perform decoding of
// unfinished data, but should be faster
// template <DecStreamProvider TStreamProvider,
//     intf::EventCallback TCallback>
// bool DecStream<TStreamProvider, TCallback>::decode_full_stream() {
//     uint64_t out;

//     // Read the initial tag
//     if (!fetch_internal(8, &out)) return false;
//     token_out(out, 8, TokenType::Tag);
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
//             token_out(out, 11, TokenType::IntTag);

//             goto read_column; // yes I know, very naughty
//         }
//         else {
//             // Fetch the 8 bits of the column
//             if (!fetch_internal(6, &out)) return false;
//             token_out(out, 6, TokenType::CCol);
//             cur_qcol_ = out - 1;
//         }

//         while (true) { // Row stream
//             if (!fetch_internal(2, &out)) return false;
//             cur_is_last_ = ((out >> 1) != 0);
//             cur_is_neighbour_ = ((out & 1) != 0);
//             token_out(out, 2, TokenType::Ctrl);

//             if (cur_is_neighbour_) { // Skip reading row
//                 int last = last_q_row_[cur_qcol_];
//                 if (last < 0) {
//                     throw_error(intf::EventError::QROW_ORDER_ERROR);
//                     last = 0; // try with 0
//                 }
//                 cur_qrow_ = last + 1;
//                 last_q_row_[cur_qcol_] ++;
//             }
//             else { // Read row
//                 if (!fetch_internal(8, &out)) return false;
//                 if (out > MAX_QROW) {
//                     throw_error(intf::EventError::QROW_RANGE_ERROR);
//                 }
//                 token_out(out, 8, TokenType::QRow);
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

template <DecStreamProvider TStreamProvider, concepts::EventCallback TCallback>
void DecStream<TStreamProvider, TCallback>::set_source(TStreamProvider* source) {
    source_ = source;
}

template <DecStreamProvider TStreamProvider, concepts::EventCallback TCallback>
inline void DecStream<TStreamProvider, TCallback>::reset_state() {
    state_ = DecState::TAG;
    internal_tag_ = false;
    cur_qcol_ = 0;
    cur_qrow_ = 0;
    last_q_row_ = std::array<int, ItkChip::nCCol>{-1};
    cur_is_last_ = true;
    cur_is_neighbour_ = false;
    cur_hitmap_ = 0;
    cur_hits_ = 0;
    started_evt_ = false;
}

template <DecStreamProvider TStreamProvider, concepts::EventCallback TCallback>
inline bool DecStream<TStreamProvider, TCallback>::fetch_internal(size_t N_bits, uint64_t* out) {
    assert(source_ != nullptr);
    FetchResult result = source_->fetch(N_bits, out);
    // std::cout << std::endl << "Fetching " << N_bits << " bits, result " << *out << ", code " << (int)result
    // << std::endl;

    return result == FetchResult::Okay;
}

// pad -> if less than N_bits are available, fill with 0 (for hitmap)
template <DecStreamProvider TStreamProvider, concepts::EventCallback TCallback>
inline bool DecStream<TStreamProvider, TCallback>::peek_internal(size_t N_bits, uint64_t* out, bool pad) {
    assert(source_ != nullptr);
    return source_->peek(N_bits, out, pad);
}

template <DecStreamProvider TStreamProvider, concepts::EventCallback TCallback>
inline void DecStream<TStreamProvider, TCallback>::token_out(uint64_t val, size_t N, TokenType tt) {
    if (token_out_) {
        token_out_->token_out(val, N, tt);
    }
}

}  // namespace itksw::pix::endec
