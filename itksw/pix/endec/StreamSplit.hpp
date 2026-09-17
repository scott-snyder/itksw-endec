// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "itksw/pix/defs/ChipUtils.hpp"
#include "itksw/pix/defs/ItkChip.hpp"
#include "itksw/pix/endec/DataFormat.hpp"

namespace itksw::pix::endec {

/**
 * @brief Split a frame buffer into fully-recognized, independently-decodable streams.
 *
 * Performs a single serial pass over @p frames, using the chip-type-appropriate end-of-stream
 * search (bit 63 = ES for RD53C on the current word, NS for RD53B on the following word, plus
 * chip-ID filtering) to locate each complete stream. Only complete streams are returned; a
 * trailing incomplete stream (no terminating ES/NS found) is dropped, since it cannot be
 * decoded in isolation.
 *
 * Each returned span is a self-contained input for @ref decode_stream: the decoder state
 * (@ref DecStreamState) resets per stream and no state is shared across streams, so the
 * returned slices can be decoded fully in parallel.
 *
 * @param frames         The frame buffer (ITkPix 64-bit frames, natural order).
 * @param chip_type      RD53B or RD53C, selecting the ES/NS convention.
 * @param chip_id_filter Bitmask of enabled chip IDs (bit N = chip ID N enabled).
 * @return A vector of per-stream spans into @p frames (no data copied).
 */
[[nodiscard]] inline std::vector<std::span<const uint64_t>> split_streams(std::span<const uint64_t> frames,
                                                                          defs::ChipType chip_type,
                                                                          uint8_t chip_id_filter = 0b1111) {
    std::vector<std::span<const uint64_t>> streams;
    const uint64_t* data = frames.data();
    const size_t size = frames.size();
    size_t cur = 0;

    while (cur < size) {
        // RD53C: a lone all-zero filler frame between streams is skipped (matches DecCore).
        if (chip_type == defs::ChipType::RD53C && data[cur] == 0) {
            cur += 1;
            continue;
        }

        std::optional<size_t> end = (chip_type == defs::ChipType::RD53B)
                                        ? defs::find_eos_rd53b(data, size, cur, chip_id_filter)
                                        : defs::find_eos_rd53c(data, size, cur, chip_id_filter);
        if (!end.has_value()) {
            break;  // trailing incomplete stream: not decodable in isolation
        }

        streams.emplace_back(data + cur, end.value() - cur + 1);
        cur = end.value() + 1;
    }

    return streams;
}

}  // namespace itksw::pix::endec
