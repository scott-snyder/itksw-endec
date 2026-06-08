#pragma once

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <optional>

#include "itksw/pix/endec/BinaryTree.hpp"
#include "itksw/pix/endec/DecStreamDefs.hpp"
#include "itksw/pix/defs/ItkChip.hpp"
#include "itksw/pix/endec/intf/options.hpp"

namespace itksw::pix::endec {

static constexpr int DECSTREAM2_MAX_QCOL = defs::ItkChip::nCCol - 1;
static constexpr int DECSTREAM2_MAX_QROW = defs::ItkChip::nQRow - 1;

struct DecStream2State {
    bool started_evt = false;
    DecState state = DecState::TAG;
    bool internal_tag = false;
    int cur_qcol = 0;
    int cur_qrow = 0;
    std::array<int, defs::ItkChip::nCCol> last_q_row{};
    bool cur_is_last = true;
    bool cur_is_neighbour = false;
    uint32_t cur_hitmap = 0;
    int cur_hits = 0;
};

inline void reset_state(DecStream2State& state) {
    state.started_evt = false;
    state.state = DecState::TAG;
    state.internal_tag = false;
    state.cur_qcol = 0;
    state.cur_qrow = 0;
    state.last_q_row.fill(-1);
    state.cur_is_last = true;
    state.cur_is_neighbour = false;
    state.cur_hitmap = 0;
    state.cur_hits = 0;
}

template <DecStreamProvider TStreamProvider>
inline bool fetch_internal(TStreamProvider& source, size_t N_bits, uint64_t* out) {
    FetchResult result = source.fetch(N_bits, out);
    return result == FetchResult::Okay;
}

template <DecStreamProvider TStreamProvider>
inline bool peek_internal(TStreamProvider& source, size_t N_bits, uint64_t* out, bool pad = false) {
    return source.peek(N_bits, out, pad);
}

template <DebugEventCallback TDebugEventCallback>
inline void token_out(TDebugEventCallback& debug_cb, uint64_t val, size_t N, TokenType tt) {
    debug_cb.token_out(val, N, tt);
}

template <concepts::EventCallback TCallback>
inline void throw_error(DecStream2State& state, TCallback& cb, intf::EventError::error_t code) {
    intf::EventError error{.code = code, .qcol = (uint8_t)state.cur_qcol, .qrow = (uint8_t)state.cur_qrow};
    int retval = cb.on_error(error);
    if (retval == 1) {
        if (state.started_evt) {
            cb.evt_done();
            state.started_evt = false;
        }
        state.state = DecState::ERROR;
    }
}

template <DecStreamProvider TStreamProvider, DebugEventCallback TDebugEventCallback>
inline bool decode_hitmap(DecStream2State& state, TStreamProvider& source, TDebugEventCallback& debug_cb) {
    uint64_t out;
    if (!peek_internal(source, 30, &out, true)) return false;

    auto len = BinaryTreeLUT::decode(out, state.cur_hitmap);
    if (!fetch_internal(source, len, &out)) {
        return false;
    }
    token_out(debug_cb, out, len, TokenType::Hitmap);
    state.cur_hits = BinaryTreeLUT::hit_lut_length[state.cur_hitmap];

    return true;
}

template <concepts::EventCallback TCallback,
          DecStreamProvider TStreamProvider,
          DebugEventCallback TDebugEventCallback>
inline bool decode_tots(DecStream2State& state,
                        TCallback& cb,
                        TStreamProvider& source,
                        TDebugEventCallback& debug_cb,
                        bool hitmap_only) {
    uint64_t out = 0;

    if (!hitmap_only) {
        if (!fetch_internal(source, state.cur_hits * 4, &out)) {
            return false;
        }
        token_out(debug_cb, out, 4 * state.cur_hits, TokenType::ToT);
    }

    if (state.cur_qcol <= DECSTREAM2_MAX_QCOL && state.cur_qrow <= DECSTREAM2_MAX_QROW) {
        int hit_count = state.cur_hits;
        auto h = BinaryTreeLUT::hit_lut[state.cur_hitmap];
        uint16_t col_base = state.cur_qcol * defs::ItkChip::nColInCCol;
        uint16_t row_base = state.cur_qrow * defs::ItkChip::nRowInQRow;
        for (int i = 0; i < state.cur_hits; ++i) {
            uint16_t col = col_base + uint16_t(h[i].first);
            uint16_t row = row_base + uint16_t(h[i].second);
            hit_count--;

            uint16_t tot = 0;
            if (!hitmap_only) {
                tot = ((out >> (hit_count * 4)) & 0xf);
            }
            cb.add_hit(col, row, tot);
        }
    }

    return true;
}

template <DecStreamProvider TStreamProvider,
          concepts::EventCallback TCallback,
          DebugEventCallback TDebugEventCallback>
inline void decstream2_end_stream(const intf::Options& opt,
                                  TCallback& cb,
                                  TStreamProvider&,
                                  TDebugEventCallback&,
                                  DecStream2State& state) {
    if (state.started_evt) {
        bool valid_end_state = false;
        if (opt.en_eos) {
            valid_end_state = (state.state == DecState::EOS || state.state == DecState::DONE);
        }
        else {
            valid_end_state =
                (state.state == DecState::EOS
                 || state.state == DecState::DONE
                 || state.state == DecState::COL1
                 || state.state == DecState::COL2);
        }
        if (!valid_end_state) {
            throw_error(state, cb, intf::EventError::TRUNCATED_STREAM);
        }

        cb.evt_done();
    }

    state.started_evt = false;
}

/**
 * @brief Decode until the input blocks or the stream reaches a terminal state.
 *
 * @return true if at least one token/action was decoded, false otherwise.
 */
template <DecStreamProvider TStreamProvider,
          concepts::EventCallback TCallback,
          DebugEventCallback TDebugEventCallback>
inline void decstream2_decode_available(const intf::Options& opt,
                                        TCallback& cb,
                                        TStreamProvider& source,
                                        TDebugEventCallback& debug_cb,
                                        DecStream2State& state) {
    uint64_t out = 0;

    switch (state.state) {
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
        return;
    }

read_tag:
    if (!fetch_internal(source, 8, &out)) {
        state.state = DecState::TAG;
        return;
    }
    if (state.internal_tag) {
        cb.evt_next(out & 0xff);
        state.started_evt = true;
        token_out(debug_cb, 0b111 << 8 | out, 11, TokenType::IntTag);
    } else {
        cb.evt_init(out & 0xff);
        state.started_evt = true;
        token_out(debug_cb, out, 8, TokenType::Tag);
    }

read_col1:
    if (!state.cur_is_last) {
        goto read_ctrl_bits;
    }

    if (!fetch_internal(source, 3, &out)) {
        state.state = DecState::COL1;
        return;
    }

    if (out == 0b111) {
        reset_state(state);
        state.internal_tag = true;
        cb.evt_done();
        state.started_evt = false;
        goto read_tag;
    }

    state.cur_qcol = out << 3;

read_col2:
    if (!fetch_internal(source, 3, &out)) {
        state.state = DecState::COL2;
        return;
    }

    state.cur_qcol |= out;
    if (state.cur_qcol == 0) {
        goto finish_eos;
    }

    state.cur_qcol--;
    token_out(debug_cb, state.cur_qcol, 6, TokenType::CCol);
    if (state.cur_qcol > DECSTREAM2_MAX_QCOL) {
        throw_error(state, cb, intf::EventError::QCOL_RANGE_ERROR);
        if (state.state == DecState::ERROR) return;
        state.cur_qcol = 0;
    }

read_ctrl_bits:
    if (!fetch_internal(source, 2, &out)) {
        state.state = DecState::CTRL_BITS;
        return;
    }

    token_out(debug_cb, out, 2, TokenType::Ctrl);
    state.cur_is_last = (out & 0b10) != 0;
    state.cur_is_neighbour = (out & 0b01) != 0;

read_row:
    if (state.cur_is_neighbour) {
        int last = state.last_q_row[state.cur_qcol];
        if (last < 0) {
            throw_error(state, cb, intf::EventError::QROW_ORDER_ERROR);
            if (state.state == DecState::ERROR) return;
            last = 0;
        }
        state.cur_qrow = last + 1;
        state.last_q_row[state.cur_qcol]++;
    } else {
        if (!fetch_internal(source, 8, &out)) {
            state.state = DecState::ROW;
            return;
        }

        if (out > DECSTREAM2_MAX_QROW) {
            throw_error(state, cb, intf::EventError::QROW_RANGE_ERROR);
            if (state.state == DecState::ERROR) return;
        }
        token_out(debug_cb, out, 8, TokenType::QRow);
        state.cur_qrow = out;
        state.last_q_row[state.cur_qcol] = state.cur_qrow;
    }

read_hitmap:
    if (!decode_hitmap(state, source, debug_cb)) {
        state.state = DecState::HMAP;
        return;
    }

    if (opt.drop_tot) {
        bool tot_success = decode_tots(state, cb, source, debug_cb, true);
        assert(tot_success);
        if (state.state == DecState::ERROR) return;
    } else {
read_tots:
        if (!decode_tots(state, cb, source, debug_cb, false)) {
            state.state = DecState::TOTS;
            return;
        }
        if (state.state == DecState::ERROR) return;
    }

    if (state.cur_is_last) {
        goto read_col1;
    }
    goto read_ctrl_bits;

finish_eos:
    state.state = DecState::EOS;
    std::optional<intf::EventError::error_t> maybe_error = source.reached_eos();
    if (maybe_error.has_value()) {
        throw_error(state, cb, maybe_error.value());
        if (state.state == DecState::ERROR) return;
    }
    cb.evt_done();
    state.started_evt = false;
    state.state = DecState::DONE;
}

/**
 * @brief Resumable ITkPix bit-stream decoder using continuation labels.
 *
 * This is an experimental alternative to DecStream. It keeps the same logical
 * resume state, but the normal decoding path runs as straight-line/looping code
 * and only dispatches on state when entering after a previous short read.
 */
template <DecStreamProvider TStreamProvider,
          concepts::EventCallback TCallback,
          DebugEventCallback TDebugEventCallback>
class DecStream2 {
public:
    using EventCallback = TCallback;
    using DebugCallback = TDebugEventCallback;
    using State = DecStream2State;

    ~DecStream2() = default;

    DecStream2(intf::Options opt, EventCallback& cb, TStreamProvider& source, DebugCallback& debug_cb)
        : opt_(opt), cb_(cb), source_(source), debug_cb_(debug_cb) {
        reset_state(state_);
    }

    void end_stream() {
        decstream2_end_stream(opt_, cb_, source_, debug_cb_, state_);
    }

    inline void decode_available() {
        decstream2_decode_available(opt_, cb_, source_, debug_cb_, state_);
    }

    State& state() { return state_; }
    const State& state() const { return state_; }

private:
    intf::Options opt_;
    EventCallback& cb_;
    TStreamProvider& source_;
    DebugCallback& debug_cb_;
    State state_;
};

}  // namespace itksw::pix::endec
