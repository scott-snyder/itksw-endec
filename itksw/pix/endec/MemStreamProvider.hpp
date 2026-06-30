#pragma once

#include <algorithm>
#include <cassert>
#include <cstdint>

#include "itksw/pix/defs/ChipUtils.hpp"
#include "itksw/pix/endec/DecStreamDefs.hpp"

namespace itksw::pix::endec {

/**
 * @brief The read position inside a bitstream split into multiple words.
 */
struct MemStreamState {
    /**
     * @brief The index of the current word in the stream.
     */
    size_t index;
    /**
     * @brief The current bit position in the word.
     *
     * It is counted from the least significant bit (LSB),
     * so 0 marks the end of the word, 1 is the last bit, 2 the second last bit, etc.
     */
    size_t bit;
};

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
          data_(data),
          data_size_(data_size),
          frame_size_(frame_size),
          chip_id_filter_(chip_id_filter) {
        assert(frame_size > 1 && frame_size <= 64);
    }

    inline MemStreamState get_position() const {
        return state_;
    }

    inline void set_position(MemStreamState state) {
        assert(state.index <= data_size_);
        assert(state.bit <= frame_size_);
        state_ = state;
    }

    /**
     * @brief Read N bits from the stream into out. Advances the read position.
     *
     * @param N_bits The number of bits to read from the stream
     * @param out The output buffer to read the bits into
     * @return FetchResult The result of the fetch operation
     */
    inline bool fetch(size_t N_bits, uint64_t* out) {
        assert(N_bits <= 64);
        int N_bits_int = static_cast<int>(N_bits);
        MemStreamState copy_state = state_;
        FetchResult res = read(&copy_state, &N_bits_int, out);
        if (res == FetchResult::Okay) {
            state_ = copy_state;
        }
        return res == FetchResult::Okay;
    }

    /**
     * @brief Read N bits from the stream into out without advancing the read position.
     *
     * @param N_bits The number of bits to read from the stream
     * @param out The output buffer to read the bits into
     * @param pad Whether to pad the output with zeros if there are not enough bits
     * @return true if the read was successful, false otherwise
     */
    inline bool peek(size_t N_bits, uint64_t* out, bool pad = false) {
        assert(N_bits <= 64);
        int N_bits_int = static_cast<int>(N_bits);
        MemStreamState copy_state = state_;

        FetchResult res = read(&copy_state, &N_bits_int, out);
        if (res != FetchResult::Okay) {
            if (pad) {
                // We have some unread bits, need to shift by that amount
                *out = *out << N_bits_int;
                return true;
            } else {
                return false;
            }
        } else {
            return true;
        }
    }

    /**
     * @brief Callback from the decoder to notify that the end of stream has been reached based on the internal
     * state machine.
     * @return std::optional<itk::pix::endec::EventErrorCode> The errors this callback has detected.
     */
    inline std::optional<intf::EventErrorCode> reached_eos() {
        // Check current frame
        if (defs::bit_extract(data_[state_.index], state_.bit, 0) != 0) {
            return intf::EventErrorCode::DATA_AFTER_EOS;
        }
        // Check following frames (matching chip ID)
        for (size_t idx = state_.index + 1; idx < data_size_; idx++) {
            if (defs::read_header(data_[idx]) == 1 && defs::check_chip_id(data_[idx], chip_id_filter_)) {
                break;
            }
            if (defs::bit_extract(data_[idx], frame_size_ - 1, 0) != 0 &&
                defs::check_chip_id(data_[idx], chip_id_filter_)) {
                return intf::EventErrorCode::DATA_AFTER_EOS;
            }
        }
        return {};
    }

   private:
    // Reads N_bits_ref bits from the stream into out.
    // The FetchResult after reading is returned.
    // The referenced state is modified.
    // In case of an early return N_bits_ref contains the number
    // of bits which were not read.
    // In case of a successful read, it is 0.
    inline FetchResult read(MemStreamState* state_ref, int* N_bits_ref, uint64_t* out) {
        assert(*N_bits_ref <= 64);  // Can't output more on uint64_t out

        auto check_id_mismatch = [&]() -> bool {
            if (state_ref->index >= data_size_) {
                return true;
            }
            return !defs::check_chip_id(data_[state_ref->index], chip_id_filter_);
        };

        // Now build the output without further checks
        *out = 0;
        while (*N_bits_ref > 0) {
            // check if we need to get a new frame
            if (state_ref->bit == 0 || check_id_mismatch()) {
                do {
                    if (state_ref->index + 1 >= data_size_) {
                        return FetchResult::EndOfData;
                    }

                    // Fetch new word
                    state_ref->index += 1;
                    state_ref->bit = frame_size_;

                    // Repeat if the new frame has a chip ID that we don't care about
                } while (check_id_mismatch());
            }

            int bits_to_read = std::min(*N_bits_ref, static_cast<int>(state_ref->bit));
            int top_bit = static_cast<int>(state_ref->bit) - 1;  // e.g cur_bits_ = 4, N=4 -> 3 downto 0
            int bot_bit = static_cast<int>(state_ref->bit) - bits_to_read;
            uint64_t data_from_cur_frame = defs::bit_extract(data_[state_ref->index], top_bit, bot_bit);
            *out = (*out << bits_to_read) | data_from_cur_frame;
            *N_bits_ref -= bits_to_read;
            state_ref->bit -= bits_to_read;
        }

        return FetchResult::Okay;
    }

    MemStreamState state_;

    const size_t frame_size_;  // Number of bits in frame excluding status bits
    const uint64_t* data_;
    const size_t data_size_;
    const uint8_t chip_id_filter_;  // bit N -> enables reading from chip id N
};

}  // namespace itksw::pix::endec
