// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <optional>

#include "itksw/pix/defs/ItkChip.hpp"
#include "itksw/pix/endec/BinaryTree.hpp"
#include "itksw/pix/endec/DataFormat.hpp"
#include "itksw/pix/endec/DecStream.hpp"
#include "itksw/pix/endec/DecStreamDefs.hpp"
#include "itksw/pix/endec/concepts/DebugEventCallback.hpp"
#include "itksw/pix/endec/concepts/EventCallback.hpp"
#include "itksw/pix/endec/intf/Options.hpp"

namespace itksw::pix::endec {

struct DecStreamState {
    bool started_evt = false;
    DecState state = DecState::TAG;
    bool internal_tag = false;
    int cur_qcol = 0;
    int cur_qrow = 0;
    std::array<int, defs::ItkChip::N_C_COL> last_q_row{};
    bool cur_is_last = true;
    bool cur_is_neighbour = false;
    uint32_t cur_hitmap = 0;
    int cur_hits = 0;

    void reset() {
        started_evt = false;
        state = DecState::TAG;
        internal_tag = false;
        cur_qcol = 0;
        cur_qrow = 0;
        last_q_row.fill(-1);
        cur_is_last = true;
        cur_is_neighbour = false;
        cur_hitmap = 0;
        cur_hits = 0;
    }
};

template <concepts::EventCallback TCallback, DecStreamProvider TStreamProvider>
inline void throw_error(DecStreamState& state, TCallback& cb, TStreamProvider& source, const DataFormat& fmt,
                        MemStreamState position, intf::EventErrorCode code) {
    intf::EventError error{.code = code, .qcol = (uint8_t)state.cur_qcol, .qrow = (uint8_t)state.cur_qrow};
    auto retval = cb.on_error(error, ErrorContext{.stream = source.get_context(), .position = position, .format = fmt});
    if (retval == intf::ErrorRecoveryStrategy::DROP_EVENT) {
        if (state.started_evt) {
            cb.evt_done();
            state.started_evt = false;
        }
        state.state = DecState::ERROR;
    }
}

template <concepts::EventCallback TCallback, DecStreamProvider TStreamProvider>
inline void throw_error(DecStreamState& state, TCallback& cb, TStreamProvider& source, const DataFormat& fmt,
                        intf::EventErrorCode code) {
    throw_error(state, cb, source, fmt, source.get_position(), code);
}

template <DecStreamProvider TStreamProvider, concepts::DebugEventCallback TDebugEventCallback>
inline void on_token(TStreamProvider& source, TDebugEventCallback& debug_cb, uint64_t val, size_t n, TokenType tt) {
    debug_cb.on_token(val, n, tt, source.get_position());
}

template <DecStreamProvider TStreamProvider, concepts::DebugEventCallback TDebugEventCallback>
inline bool decode_hitmap(DecStreamState& state, TStreamProvider& source, TDebugEventCallback& debug_cb) {
    uint64_t out;
    if (!source.peek(30, &out, true)) return false;

    auto len = BinaryTreeLUT::decode(out, state.cur_hitmap);
    // Advance past the token without re-extracting it (the value is already in `out` from the
    // peek above); left-justify the consumed bits to match what fetch(len) would have returned.
    if (!source.skip(len)) {
        return false;
    }
    on_token(source, debug_cb, out >> (30 - len), len, TokenType::HITMAP);
    state.cur_hits = std::popcount(static_cast<uint16_t>(state.cur_hitmap));

    return true;
}

template <concepts::EventCallback TCallback, DecStreamProvider TStreamProvider,
          concepts::DebugEventCallback TDebugEventCallback>
inline bool decode_tots(DecStreamState& state, TCallback& cb, TStreamProvider& source, TDebugEventCallback& debug_cb,
                        bool hitmap_only) {
    uint64_t out = 0;

    if (!hitmap_only) {
        if (!source.fetch(state.cur_hits * 4, &out)) {
            return false;
        }
        on_token(source, debug_cb, out, 4 * state.cur_hits, TokenType::TOT);
    }

    if (state.cur_qcol <= MAX_QCOL && state.cur_qrow <= MAX_QROW) {
        int hit_count = state.cur_hits;
        uint16_t col_base = state.cur_qcol * defs::ItkChip::N_COL_IN_C_COL;
        uint16_t row_base = state.cur_qrow * defs::ItkChip::N_ROW_IN_Q_ROW;
        // Walk the set bits directly (tzcnt + blsr) instead of indexing a 2 MB position LUT.
        uint32_t remaining = state.cur_hitmap & 0xffff;
        while (remaining != 0) {
            uint32_t bit = std::countr_zero(remaining);
            remaining &= remaining - 1;  // clear lowest set bit
            uint16_t col = col_base + static_cast<uint16_t>(bit & 7);
            uint16_t row = row_base + static_cast<uint16_t>(bit >> 3);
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

template <DecStreamProvider TStreamProvider, concepts::EventCallback TCallback,
          concepts::DebugEventCallback TDebugEventCallback>
inline void decode_stream_end(const DataFormat& fmt, TCallback& cb, TStreamProvider& source, TDebugEventCallback&,
                              DecStreamState& state) {
    const intf::Options& opt = fmt.options;
    if (state.started_evt) {
        bool valid_end_state = false;
        if (opt.en_eos) {
            valid_end_state = (state.state == DecState::EOS || state.state == DecState::DONE);
        } else {
            valid_end_state = (state.state == DecState::EOS || state.state == DecState::DONE ||
                               state.state == DecState::COL1 || state.state == DecState::COL2);
        }
        if (!valid_end_state) {
            throw_error(state, cb, source, fmt, intf::EventErrorCode::TRUNCATED_STREAM);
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
template <DecStreamProvider TStreamProvider, concepts::EventCallback TCallback,
          concepts::DebugEventCallback TDebugEventCallback>
inline void decode_stream(const DataFormat& fmt, TCallback& cb,
                          TStreamProvider& source,  // NOLINT(readability-function-cognitive-complexity)
                          TDebugEventCallback& debug_cb, DecStreamState& state) {
    const intf::Options& opt = fmt.options;
    uint64_t out = 0;
    MemStreamState token_position{.index = 0, .bit = 0};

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
    if (!source.fetch(8, &out)) {
        state.state = DecState::TAG;
        return;
    }
    if (state.internal_tag) {
        cb.evt_next(out & 0xff);
        state.started_evt = true;
        on_token(source, debug_cb, 0b111 << 8 | out, 11, TokenType::INT_TAG);
    } else {
        cb.evt_init(out & 0xff);
        state.started_evt = true;
        on_token(source, debug_cb, out, 8, TokenType::TAG);
    }

read_col1:
    if (!state.cur_is_last) {
        goto read_ctrl_bits;
    }

    token_position = source.get_position();
    if (!source.fetch(3, &out)) {
        state.state = DecState::COL1;
        return;
    }

    if (out == 0b111) {
        state.reset();
        state.internal_tag = true;
        cb.evt_done();
        state.started_evt = false;
        goto read_tag;
    }

    state.cur_qcol = out << 3;

read_col2:
    if (!source.fetch(3, &out)) {
        state.state = DecState::COL2;
        return;
    }

    state.cur_qcol |= out;
    if (state.cur_qcol == 0) {
        goto finish_eos;
    }

    state.cur_qcol--;
    on_token(source, debug_cb, state.cur_qcol, 6, TokenType::C_COL);
    if (state.cur_qcol > MAX_QCOL) {
        throw_error(state, cb, source, fmt, token_position, intf::EventErrorCode::QCOL_RANGE_ERROR);
        if (state.state == DecState::ERROR) return;
        state.cur_qcol = 0;
    }

read_ctrl_bits:
    if (!source.fetch(2, &out)) {
        state.state = DecState::CTRL_BITS;
        return;
    }

    on_token(source, debug_cb, out, 2, TokenType::CTRL);
    state.cur_is_last = (out & 0b10) != 0;
    state.cur_is_neighbour = (out & 0b01) != 0;

read_row:
    if (state.cur_is_neighbour) {
        int last = state.last_q_row[state.cur_qcol];
        if (last < 0) {
            throw_error(state, cb, source, fmt, source.get_position(), intf::EventErrorCode::QROW_ORDER_ERROR);
            if (state.state == DecState::ERROR) return;
            last = 0;
        }
        state.cur_qrow = last + 1;
        state.last_q_row[state.cur_qcol]++;
    } else {
        token_position = source.get_position();
        if (!source.fetch(8, &out)) {
            state.state = DecState::ROW;
            return;
        }

        if (out > MAX_QROW) {
            throw_error(state, cb, source, fmt, token_position, intf::EventErrorCode::QROW_RANGE_ERROR);
            if (state.state == DecState::ERROR) return;
        }
        on_token(source, debug_cb, out, 8, TokenType::Q_ROW);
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
    std::optional<intf::EventErrorCode> maybe_error = source.reached_eos();
    if (maybe_error.has_value()) {
        throw_error(state, cb, source, fmt, maybe_error.value());
        if (state.state == DecState::ERROR) return;
    }
    cb.evt_done();
    state.started_evt = false;
    state.state = DecState::DONE;
}

}  // namespace itksw::pix::endec
