// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <algorithm>
#include <cassert>
#include <cstdint>

#include "itksw/pix/defs/ChipUtils.hpp"
#include "itksw/pix/endec/DecStreamDefs.hpp"

namespace itksw::pix::endec {

/**
 * @brief An input to DecStream that reads the variable-length bit tokens from a memory buffer.
 */
class MemStreamProvider {
   public:
    /**
     * @brief Construct a new MemStreamProvider object
     *
     * @param data The pointer to the data to read from
     * @param data_size The size of the data buffer in bytes
     * @param frame_size The number of bits in a frame excluding ID/NS/ES bits
     * @param chip_id_filter Nth bit high enables reading chip ID N
     */
    MemStreamProvider(const uint64_t* data, size_t data_size,
                      size_t frame_size,  // number of bits in frame excluding status bits
                      uint8_t chip_id_filter = 0b1111)
        : state_(MemStreamState{.index = 0, .bit = frame_size}),
          FRAME_SIZE(frame_size),
          data_(data),
          DATA_SIZE(data_size),
          CHIP_ID_FILTER(chip_id_filter) {
        assert(frame_size > 1 && frame_size <= 64);
    }

    MemStreamState get_position() const {
        return state_;
    }

    MemStreamContext get_context() const {
        return MemStreamContext{.data = std::span<const uint64_t>(data_, DATA_SIZE), .frame_size = FRAME_SIZE};
    }

    void set_position(MemStreamState state) {
        assert(state.index <= DATA_SIZE);
        assert(state.bit <= FRAME_SIZE);
        state_ = state;
    }

    /**
     * @brief Read N bits from the stream into out. Advances the read position.
     *
     * @param n_bits The number of bits to read from the stream
     * @param out The output buffer to read the bits into
     * @return FetchResult The result of the fetch operation
     */
    bool fetch(size_t n_bits, uint64_t* out) {
        assert(n_bits <= 64);
        int n_bits_int = static_cast<int>(n_bits);
        MemStreamState copy_state = state_;
        FetchResult res = read(&copy_state, &n_bits_int, out);
        if (res == FetchResult::OKAY) {
            state_ = copy_state;
        }
        return res == FetchResult::OKAY;
    }

    /**
     * @brief Advance the read pointer past n_bits without materializing them.
     *
     * This provider filters frames by chip ID, so a skipped span may cross over non-matching
     * frames; deferring to fetch() keeps that frame-skipping logic in one place (matching the
     * Rust MemStreamProvider, which uses the same fetch-based fallback).
     */
    bool skip(size_t n_bits) {
        uint64_t discard = 0;
        return fetch(n_bits, &discard);
    }

    /**
     * @brief Read N bits from the stream into out without advancing the read position.
     *
     * @param n_bits The number of bits to read from the stream
     * @param out The output buffer to read the bits into
     * @param pad Whether to pad the output with zeros if there are not enough bits
     * @return true if the read was successful, false otherwise
     */
    bool peek(size_t n_bits, uint64_t* out, bool pad = false) {
        assert(n_bits <= 64);
        int n_bits_int = static_cast<int>(n_bits);
        MemStreamState copy_state = state_;

        FetchResult res = read(&copy_state, &n_bits_int, out);
        if (res != FetchResult::OKAY) {
            if (pad) {
                // We have some unread bits, need to shift by that amount
                *out = *out << n_bits_int;
                return true;
            }
            return false;
        }
        return true;
    }

    /**
     * @brief Callback from the decoder to notify that the end of stream has been reached based on the internal
     * state machine.
     * @return std::optional<itk::pix::endec::EventErrorCode> The errors this callback has detected.
     */
    std::optional<intf::EventErrorCode> reached_eos() {
        // Check current frame
        if (defs::bit_extract(data_[state_.index], state_.bit, 0) != 0) {
            return intf::EventErrorCode::DATA_AFTER_EOS;
        }
        // Check following frames (matching chip ID)
        for (size_t idx = state_.index + 1; idx < DATA_SIZE; idx++) {
            if (defs::read_header(data_[idx]) == 1 && defs::check_chip_id(data_[idx], CHIP_ID_FILTER)) {
                break;
            }
            if (defs::bit_extract(data_[idx], FRAME_SIZE - 1, 0) != 0 &&
                defs::check_chip_id(data_[idx], CHIP_ID_FILTER)) {
                return intf::EventErrorCode::DATA_AFTER_EOS;
            }
        }
        return {};
    }

   private:
    // Reads n_bits_ref bits from the stream into out.
    // The FetchResult after reading is returned.
    // The referenced state is modified.
    // In case of an early return n_bits_ref contains the number
    // of bits which were not read.
    // In case of a successful read, it is 0.
    FetchResult read(MemStreamState* state_ref, int* n_bits_ref, uint64_t* out) {
        assert(*n_bits_ref <= 64);  // Can't output more on uint64_t out

        auto check_id_mismatch = [&]() -> bool {
            if (state_ref->index >= DATA_SIZE) {
                return true;
            }
            return !defs::check_chip_id(data_[state_ref->index], CHIP_ID_FILTER);
        };

        // Now build the output without further checks
        *out = 0;
        while (*n_bits_ref > 0) {
            // check if we need to get a new frame
            if (state_ref->bit == 0 || check_id_mismatch()) {
                do {
                    if (state_ref->index + 1 >= DATA_SIZE) {
                        return FetchResult::END_OF_DATA;
                    }

                    // Fetch new word
                    state_ref->index += 1;
                    state_ref->bit = FRAME_SIZE;

                    // Repeat if the new frame has a chip ID that we don't care about
                } while (check_id_mismatch());
            }

            int bits_to_read = std::min(*n_bits_ref, static_cast<int>(state_ref->bit));
            int top_bit = static_cast<int>(state_ref->bit) - 1;  // e.g cur_bits_ = 4, N=4 -> 3 downto 0
            int bot_bit = static_cast<int>(state_ref->bit) - bits_to_read;
            uint64_t data_from_cur_frame = defs::bit_extract(data_[state_ref->index], top_bit, bot_bit);
            *out = (*out << bits_to_read) | data_from_cur_frame;
            *n_bits_ref -= bits_to_read;
            state_ref->bit -= bits_to_read;
        }

        return FetchResult::OKAY;
    }

    MemStreamState state_;

    const size_t FRAME_SIZE;  // Number of bits in frame excluding status bits
    const uint64_t* data_;
    const size_t DATA_SIZE;
    const uint8_t CHIP_ID_FILTER;  // bit N -> enables reading from chip id N
};

}  // namespace itksw::pix::endec
