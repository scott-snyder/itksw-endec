#pragma once

#include <array>
#include <cassert>
#include <cstdint>

#include "itksw/pix/endec/BinaryTree.hpp"
#include "itksw/pix/endec/DecStreamDefs.hpp"
#include "itksw/pix/defs/ItkChip.hpp"
#include "itksw/pix/endec/intf/options.hpp"

namespace itksw::pix::endec {

static constexpr int DECSTREAM2_MAX_QCOL = defs::ItkChip::nCCol - 1;
static constexpr int DECSTREAM2_MAX_QROW = defs::ItkChip::nQRow - 1;

/**
 * @brief Resumable ITkPix bit-stream decoder using continuation labels.
 *
 * This is an experimental alternative to DecStream. It keeps the same logical
 * resume state, but the normal decoding path runs as straight-line/looping code
 * and only dispatches on state when entering after a previous short read.
 */
template <DecStreamProvider TStreamProvider,
          concepts::EventCallback TCallback,
          DebugEventCallback TDebugEventCallback = DebugEventVoid>
class DecStream2 {
public:
    using EventCallback = TCallback;
    using DebugCallback = TDebugEventCallback;

private:
    inline bool fetch_internal(size_t N_bits, uint64_t* out) {
        FetchResult result = source_.fetch(N_bits, out);
        return result == FetchResult::Okay;
    }

    inline bool peek_internal(size_t N_bits, uint64_t* out, bool pad = false) {
        return source_.peek(N_bits, out, pad);
    }

    inline void token_out(uint64_t val, size_t N, TokenType tt) {
        debug_cb_.token_out(val, N, tt);
    }

    inline void throw_error(intf::EventError::error_t code) {
        intf::EventError error{.code = code, .qcol = (uint8_t)cur_qcol_, .qrow = (uint8_t)cur_qrow_};
        int retval = cb_.on_error(error);
        if (retval == 1) {
            if (started_evt_) {
                cb_.evt_done();
                started_evt_ = false;
            }
            state_ = DecState::ERROR;
        }
    }

    inline void reset_state() {
        state_ = DecState::TAG;
        internal_tag_ = false;
        cur_qcol_ = 0;
        cur_qrow_ = 0;
        last_q_row_ = std::array<int, defs::ItkChip::nCCol>{-1};
        cur_is_last_ = true;
        cur_is_neighbour_ = false;
        cur_hitmap_ = 0;
        cur_hits_ = 0;
        started_evt_ = false;
    }

    inline bool decode_hitmap() {
        uint64_t out;
        if (!peek_internal(30, &out, true)) return false;

        auto len = BinaryTreeLUT::decode(out, cur_hitmap_);
        if (!fetch_internal(len, &out)) {
            return false;
        }
        token_out(out, len, TokenType::Hitmap);
        cur_hits_ = BinaryTreeLUT::hit_lut_length[cur_hitmap_];

        return true;
    }

    inline bool decode_tots(bool hitmap_only) {
        uint64_t out = 0;

        if (!hitmap_only) {
            if (!fetch_internal(cur_hits_ * 4, &out)) {
                return false;
            }
            token_out(out, 4 * cur_hits_, TokenType::ToT);
        }

        if (cur_qcol_ <= DECSTREAM2_MAX_QCOL && cur_qrow_ <= DECSTREAM2_MAX_QROW) {
            if (cb_behav_ == DecCBType::HIT) {
                int hit_count = cur_hits_;
                auto h = BinaryTreeLUT::hit_lut[cur_hitmap_];
                uint16_t col_base = cur_qcol_ * defs::ItkChip::nColInCCol;
                uint16_t row_base = cur_qrow_ * defs::ItkChip::nRowInQRow;
                for (int i = 0; i < cur_hits_; ++i) {
                    uint16_t col = col_base + uint16_t(h[i].first);
                    uint16_t row = row_base + uint16_t(h[i].second);
                    hit_count--;

                    uint16_t tot = 0;
                    if (!hitmap_only) {
                        tot = ((out >> (hit_count * 4)) & 0xf);
                    }
                    cb_.add_hit(col, row, tot);
                }
            } else if (cb_behav_ == DecCBType::HITMAP_TOT) {
                assert(false);
            } else if (cb_behav_ == DecCBType::QCORE_TOT) {
                assert(false);
            }
        }

        return true;
    }

    intf::Options opt_;
    EventCallback& cb_;
    TStreamProvider& source_;
    DecCBType cb_behav_;
    DebugCallback& debug_cb_;

    bool started_evt_;
    DecState state_;
    bool internal_tag_;
    int cur_qcol_;
    int cur_qrow_;
    std::array<int, defs::ItkChip::nCCol> last_q_row_;
    bool cur_is_last_;
    bool cur_is_neighbour_;
    uint32_t cur_hitmap_;
    int cur_hits_;

public:
    ~DecStream2() = default;

    DecStream2(intf::Options opt, EventCallback& cb, TStreamProvider& source, DecCBType cb_behav,
               DebugCallback& debug_cb)
        : opt_(opt), cb_(cb), source_(source), cb_behav_(cb_behav), debug_cb_(debug_cb) {
        reset_state();
    }

    void end_stream() {
        if (started_evt_) {
            bool valid_end_state = false;
            if (opt_.en_eos) {
                valid_end_state = (state_ == DecState::EOS || state_ == DecState::DONE);
            }
            else {
                valid_end_state =
                    (state_ == DecState::EOS
                     || state_ == DecState::DONE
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

    /**
     * @brief Decode until the input blocks or the stream reaches a terminal state.
     *
     * @return true if at least one token/action was decoded, false otherwise.
     */
    inline bool decode_available() {
        bool did_work = false;
        uint64_t out = 0;

        switch (state_) {
        case DecState::TAG:
            goto read_tag;
        case DecState::COL1:
            goto read_col1;
        case DecState::COL2:
            goto read_col2;
        case DecState::CTRL_BITS:
            goto read_ctrl_bits;
        case DecState::ROW:
            goto read_row;
        case DecState::HMAP:
            goto read_hitmap;
        case DecState::TOTS:
            goto read_tots;
        case DecState::EOS:
            goto finish_eos;
        case DecState::DONE:
        case DecState::ERROR:
            return false;
        }

read_tag:
        if (!fetch_internal(8, &out)) {
            state_ = DecState::TAG;
            return did_work;
        }
        did_work = true;
        if (internal_tag_) {
            cb_.evt_next(out & 0xff);
            started_evt_ = true;
            token_out(0b111 << 8 | out, 11, TokenType::IntTag);
        } else {
            cb_.evt_init(out & 0xff);
            started_evt_ = true;
            token_out(out, 8, TokenType::Tag);
        }

read_col1:
        if (!cur_is_last_) {
            goto read_ctrl_bits;
        }

        if (!fetch_internal(3, &out)) {
            state_ = DecState::COL1;
            return did_work;
        }
        did_work = true;

        if (out == 0b111) {
            reset_state();
            internal_tag_ = true;
            cb_.evt_done();
            started_evt_ = false;
            goto read_tag;
        }

        cur_qcol_ = out << 3;

read_col2:
        if (!fetch_internal(3, &out)) {
            state_ = DecState::COL2;
            return did_work;
        }
        did_work = true;

        cur_qcol_ |= out;
        if (cur_qcol_ == 0) {
            goto finish_eos;
        }

        cur_qcol_--;
        token_out(cur_qcol_, 6, TokenType::CCol);
        if (cur_qcol_ > DECSTREAM2_MAX_QCOL) {
            throw_error(intf::EventError::QCOL_RANGE_ERROR);
            if (state_ == DecState::ERROR) return did_work;
            cur_qcol_ = 0;
        }

read_ctrl_bits:
        if (!fetch_internal(2, &out)) {
            state_ = DecState::CTRL_BITS;
            return did_work;
        }
        did_work = true;

        token_out(out, 2, TokenType::Ctrl);
        cur_is_last_ = (out & 0b10) != 0;
        cur_is_neighbour_ = (out & 0b01) != 0;

read_row:
        if (cur_is_neighbour_) {
            int last = last_q_row_[cur_qcol_];
            if (last < 0) {
                throw_error(intf::EventError::QROW_ORDER_ERROR);
                if (state_ == DecState::ERROR) return did_work;
                last = 0;
            }
            cur_qrow_ = last + 1;
            last_q_row_[cur_qcol_]++;
            did_work = true;
        } else {
            if (!fetch_internal(8, &out)) {
                state_ = DecState::ROW;
                return did_work;
            }
            did_work = true;

            if (out > DECSTREAM2_MAX_QROW) {
                throw_error(intf::EventError::QROW_RANGE_ERROR);
                if (state_ == DecState::ERROR) return did_work;
            }
            token_out(out, 8, TokenType::QRow);
            cur_qrow_ = out;
            last_q_row_[cur_qcol_] = cur_qrow_;
        }

read_hitmap:
        if (!decode_hitmap()) {
            state_ = DecState::HMAP;
            return did_work;
        }
        did_work = true;

        if (opt_.drop_tot) {
            bool tot_success = decode_tots(true);
            assert(tot_success);
            if (state_ == DecState::ERROR) return did_work;
        } else {
read_tots:
            if (!decode_tots(false)) {
                state_ = DecState::TOTS;
                return did_work;
            }
            did_work = true;
            if (state_ == DecState::ERROR) return did_work;
        }

        if (cur_is_last_) {
            goto read_col1;
        }
        goto read_ctrl_bits;

finish_eos:
        state_ = DecState::EOS;
        std::optional<intf::EventError::error_t> maybe_error = source_.reached_eos();
        if (maybe_error.has_value()) {
            throw_error(maybe_error.value());
            if (state_ == DecState::ERROR) return did_work;
        }
        cb_.evt_done();
        started_evt_ = false;
        state_ = DecState::DONE;
        return did_work;
    }
};

}  // namespace itksw::pix::endec
