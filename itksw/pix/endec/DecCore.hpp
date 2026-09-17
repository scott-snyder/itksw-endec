// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <span>
#include <vector>

#include "itksw/pix/defs/ItkChip.hpp"
#include "itksw/pix/endec/DataFormat.hpp"
#include "itksw/pix/endec/DecStream2.hpp"
#include "itksw/pix/endec/MemStreamProvider.hpp"
#include "itksw/pix/endec/concepts/DebugEventCallback.hpp"
#include "itksw/pix/endec/intf/DecCore.hpp"
#include "itksw/pix/endec/intf/Options.hpp"

namespace itksw::pix::endec {

/**
 * @brief An object for decoding ITkPix data frames into the events contained within. The output is given as
 * calls to a callback object.
 *
 * Calls to this object need to be done in a fixed order:
 * 1. initialize()
 * 2. Repeated calls to the decode() functions
 * 3. finalize()
 *
 * DecCore can handle multiple events present within the data.
 * DecCore can handle incomplete data. If incomplete data is supplied, it will be buffered inside DecCore
 * until a full event is received or finalize() is called.
 *
 * @tparam TCallback The type of the callback object, to be known at compile time.
 */
template <concepts::EventCallback TCallback = intf::EventCallback,
          concepts::DebugEventCallback TDebugEventCallback = DebugEventVoid>  // make generic virtual interface default
class DecCore : public intf::DecCore {
   public:
    using EventCallback = TCallback;
    using DebugCallback = TDebugEventCallback;

    /**
     * @brief Destroy the DecCore object
     */
    ~DecCore() override = default;
    /**
     * @brief Construct a new DecCore object
     *
     * @param fmt The format the input data is expected to have
     * @param cb The callback, to which the decoding result is given
     * @param debug_cb A separate callback for retrieving the tokens within the stream.
     */
    DecCore(DataFormat fmt, TCallback& cb, DebugCallback debug_cb = {}) : fmt_(fmt), cb(cb), debug_cb(debug_cb) {
        // Check for unimplemented options
        // assert(fmt.includes_tag == true);
        assert(!fmt.options.en_l1id);
        assert(!fmt.options.en_bcid);
        assert(!fmt.options.en_crc);
        assert(!fmt.options.raw_hitmap);
    }

    inline DecCore(DataFormat fmt, TCallback& cb, std::nullptr_t)
        requires std::same_as<DebugCallback, DebugEventVoid>  // NOLINT(readability-identifier-naming)
        : DecCore(fmt, cb, DebugEventVoid{}) {
    }

    /**
     * @brief Construct a new DecCore object
     *
     * This is the constructor conforming to the interface definition
     *
     * @param opt The ITkPix format options the data is expected to have
     * @param cb The callback, to which the decoding result is given
     * @param debug_cb A separate callback for retrieving the tokens within the stream.
     * @param chip_type The chip type that created the data (RD53B vs. RD53C)
     */
    inline DecCore(intf::Options opt, TCallback& cb, DebugCallback debug_cb = {},
                   defs::ChipType chip_type = defs::ChipType::RD53C)
        : fmt_(DataFormat{.chip_type = chip_type, .options = opt}), cb(cb), debug_cb(debug_cb) {
        assert(opt.en_l1id == false);
        assert(opt.en_bcid == false);
        assert(opt.en_crc == false);
        assert(opt.raw_hitmap == false);
    }

    inline DecCore(intf::Options opt, TCallback& cb, std::nullptr_t, defs::ChipType chip_type = defs::ChipType::RD53C)
        requires std::same_as<DebugCallback, DebugEventVoid>
        : DecCore(opt, cb, DebugEventVoid{}, chip_type) {
    }

    /**
     * @brief Initialize the decoder. Call this before decoding any data!
     */
    inline void initialize() final {
        buffer.clear();
    }
    /**
     * @brief Finalize the decoder. Call this after inputting the data to process buffered data!
     */
    inline void finalize() final {
        if (!buffer.empty()) {
            // For RD53C we know that the last frame has ES bit set, check for that
            if (fmt_.chip_type == defs::ChipType::RD53C) {
                auto last_frame = buffer.back();
                if (defs::read_header(last_frame) != 1) {
                    intf::EventError error{.code = intf::EventErrorCode::DROPPED_FRAMES, .qcol = 0, .qrow = 0};
                    if (cb.on_error(error, std::nullopt) == intf::ErrorRecoveryStrategy::DROP_EVENT) {
                        return;
                    }
                }
            }

            decode_buffer();
        }
    }

    /**
     * @brief Decode a single ITkPix frame
     * @param data The 64 bit ITkPix data frame
     */
    inline void decode(uint64_t data) {
        decode(std::span<uint64_t>(&data, 1));
    }

    /**
     * @brief Decode a sequence of bytes storing ITkPix frames in the FELIX output order
     * @param buff The FELIX output buffer
     */
    inline void decode(const std::span<const uint8_t> buff) final {
        // assert(buff.size()%8 == 0);
        if (buff.size() % 8 != 0) {
            cb.on_error(intf::EventError{.code = intf::EventErrorCode::TRUNCATED_STREAM, .qcol = 0, .qrow = 0},
                        std::nullopt);
        }

        size_t frames = buff.size() / 8;
        // It would be nice to have a version of this function in the future
        // to allow in-place editing of the buffer passed to this function,
        // to save this allocation
        std::vector<uint64_t> buff64(frames);
        std::memcpy(buff64.data(), buff.data(), frames * sizeof(uint64_t));

        // Need to shuffle bytes around:
        // 0x33 0x22 0x11 0x00 0x77 0x66 0x55 0x44
        // -> 0x0011223344556677
        for (auto& frame : buff64) frame = (frame >> 32) | (frame << 32);

        std::span<const uint64_t> vec_span(buff64.data(), buff64.size());
        decode(vec_span);
    }

    /**
     * @brief Decode a sequence of ITkPix frames
     * @param buff64 The ITkPix frames
     */
    inline void decode(const std::span<const uint64_t> buff64) final {
        size_t cur_idx = 0;
        const uint64_t* data = buff64.data();
        size_t data_size = buff64.size();

        // First part of the data is dedicated to a potentially unfinished stream
        // left in the buffer
        if (!buffer.empty()) {
            // If we observe ES for RD53B we know that the buffered data is fully complete
            if (fmt_.chip_type == defs::ChipType::RD53B && data_size > 0 && defs::bit_extract(data[0], 63, 63) == 1 &&
                (!fmt_.options.en_chip_id || defs::check_chip_id(data[0], chip_id_filter))) {
                decode_buffer();
                buffer.clear();
            }

            std::optional<size_t> buffered_end = find_eos(data, data_size, cur_idx);
            bool had_value = buffered_end.has_value();
            size_t end_idx = buffered_end.value_or(data_size - 1);
            if (data) {
                buffer.insert(buffer.end(), data + cur_idx, data + (end_idx - cur_idx + 1));
            }
            if (had_value) {  // can't decode if we still don't have the full stream
                decode_buffer();
                buffer.clear();
            }
            cur_idx = end_idx + 1;
        }

        // Decode streams that are fully within buff
        while (cur_idx < data_size) {
            if (data[cur_idx] == 0 && fmt_.chip_type == defs::ChipType::RD53C && fmt_.options.en_eos) {
                // When streaming data from file for RD53C,
                // the ES bit before a filler frame might have already
                // ended the event, so we skip the filler frame in this case.
                cur_idx += 1;
            } else {
                std::optional<size_t> maybe_stream_end = find_eos(data, data_size, cur_idx);
                if (!maybe_stream_end.has_value()) {
                    break;
                }

                size_t stream_end = maybe_stream_end.value();
                decode_stream(data + cur_idx, stream_end - cur_idx + 1);
                cur_idx = stream_end + 1;
            }
        }

        // place remaining frames in buffer for later decoding
        if (cur_idx < data_size) {
            buffer.insert(buffer.end(), data + cur_idx, data + data_size);
        }
    }

    /**
     * @brief Decode a sequence of bytes storing ITkPix frames in the FELIX output order
     * @param buff Buffer pointer
     * @param size Buffer size
     */
    inline void decode(const uint8_t* buff, size_t size) {
        decode({buff, size});
    }
    /**
     * @brief Decode a sequence of ITkPix frames
     * @param buff64 Buffer pointer
     * @param size64 Buffer size
     */
    inline void decode(const uint64_t* buff64, size_t size64) {
        decode({buff64, size64});
    }

    /**
     * @brief Filter the data by chip ID
     * @param filter Bitmask of which chip ID to enable (bit 0 = enable chip ID 0)
     */
    inline void set_chip_id_filter(uint8_t filter) override {
        // Doesn't work if we don't have a chip ID in the frame
        assert(fmt_.options.en_chip_id);
        chip_id_filter = filter;
    }

   private:
    /**
     * @brief Search the buffer for the end of an event starting from some index.
     * The behaviour/implementation depends on the chip type.
     * @param buffer The buffer to be searched
     * @param buffersize The buffer size
     * @param start_index  The starting index. Data before this index will be skipped
     * @return std::optional<size_t> The index of the end of the event, or nothing if it was not found.
     */
    inline std::optional<size_t> find_eos(const uint64_t* buffer, size_t buffersize, size_t start_index) const {
        switch (fmt_.chip_type) {
            case defs::ChipType::RD53B:
                return defs::find_eos_rd53b(buffer, buffersize, start_index, chip_id_filter);
            case defs::ChipType::RD53C:
                return defs::find_eos_rd53c(buffer, buffersize, start_index, chip_id_filter);
        }
        return {};  // should never be reached
    }

    /**
     * @brief Decode what is stored in the DecCore buffer, which stores incomplete events.
     */
    inline void decode_buffer() {
        decode_stream(buffer.data(), buffer.size());
    }

    // Decode the given buffer, which contains exactly one stream
    /**
     * @brief Decode exactly the given data, which is expected to contain exactly one stream
     * @param buff The data pointer
     * @param size The data size
     */
    inline void decode_stream(const uint64_t* buff, size_t size) {
        MemStreamProvider prov(buff, size, static_cast<size_t>(64 - reserved_bits(fmt_.options)), chip_id_filter);
        debug_cb.on_decode_begin(prov.get_context());

        // DecStream<MemStreamProvider, TCallback, DebugCallback> dec_stream(
        //     fmt_.options, cb, &prov, DecCBType::HIT, debug_cb);
        // dec_stream.decode_all();
        // dec_stream.finalize();

        DecStreamState dec_stream_state;
        dec_stream_state.reset();
        itksw::pix::endec::decode_stream(fmt_, cb, prov, debug_cb, dec_stream_state);
        itksw::pix::endec::decode_stream_end(fmt_, cb, prov, debug_cb, dec_stream_state);
        debug_cb.on_decode_end();
    }

    /**
     * @brief The data format the data is expected to have
     */
    DataFormat fmt_;
    /**
     * @brief Output callback reference
     */
    TCallback& cb;
    /**
     * @brief Bitmask of which chip ID to enable (bit 0 = enable chip ID 0)
     */
    uint8_t chip_id_filter = 0b1111;
    /**
     * @brief Callback for decoded debug output.
     */
    DebugCallback debug_cb;

    /**
     * @brief Storage of data in the case where incomplete events are supplied by the user.
     * Should contain at most one incomplete event.
     */
    std::vector<uint64_t> buffer;
};

static_assert(concepts::DecCore<DecCore<intf::EventCallback>>);

}  // namespace itksw::pix::endec
