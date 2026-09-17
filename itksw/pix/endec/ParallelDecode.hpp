// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>
#include <vector>

#include "itksw/pix/ds/ChipHistograms.hpp"
#include "itksw/pix/endec/DataFormat.hpp"
#include "itksw/pix/endec/DecStream2.hpp"
#include "itksw/pix/endec/MemStreamProvider.hpp"
#include "itksw/pix/endec/StreamSplit.hpp"
#include "itksw/pix/endec/callbacks/DebugEventVoid.hpp"

#ifdef _OPENMP
#include <omp.h>
#endif

namespace itksw::pix::endec {

/**
 * @brief Decode one already-recognized stream slice into @p cb.
 *
 * The slice must be exactly one complete stream (as produced by @ref split_streams). A fresh
 * @ref DecStreamState is used, so no state is shared with any other stream.
 *
 * @tparam TCallback An @ref concepts::EventCallback.
 * @param slice The frames of a single stream.
 * @param fmt   The data format.
 * @param cb    The callback to receive decoded events/hits.
 */
template <concepts::EventCallback TCallback>
inline void decode_one_stream(std::span<const uint64_t> slice, const DataFormat& fmt, TCallback& cb) {
    DebugEventVoid debug_cb;
    intf::Options opt = fmt.options;  // reserved_bits() takes a mutable reference
    MemStreamProvider prov(slice.data(), slice.size(), static_cast<size_t>(64 - reserved_bits(opt)));
    DecStreamState state;
    state.reset();
    decode_stream(fmt, cb, prov, debug_cb, state);
    decode_stream_end(fmt, cb, prov, debug_cb, state);
}

/**
 * @brief Decode a frame buffer in parallel into a combined @ref ds::ChipHistograms.
 *
 * The buffer is split into complete streams (@ref split_streams), each stream is decoded on a
 * worker thread into a private @ref TCallback, and the resulting per-thread histograms are
 * reduced by summation (@ref ds::ChipHistograms::merge). Requires that @p TCallback expose a
 * public @c histograms member (e.g. @ref HistogramCallback).
 *
 * @tparam TCallback A callback whose @c histograms member is a @ref ds::ChipHistograms.
 * @param frames         The frame buffer.
 * @param fmt            The data format.
 * @param pixel_mode     Per-pixel storage mode for the combined histograms.
 * @param chip_id_filter Chip-ID enable bitmask used both for splitting and per-stream decode.
 * @return The combined histograms over all decoded streams.
 */
template <concepts::EventCallback TCallback>
inline ds::ChipHistograms decode_histograms_parallel(std::span<const uint64_t> frames, const DataFormat& fmt,
                                                     ds::PixelStorageMode pixel_mode = ds::PixelStorageMode::FULL,
                                                     uint8_t chip_id_filter = 0b1111) {
    const auto streams = split_streams(frames, fmt.chip_type, chip_id_filter);
    ds::ChipHistograms combined(pixel_mode);
    if (streams.empty()) {
        return combined;
    }

#ifdef _OPENMP
#pragma omp parallel
    {
        TCallback local(pixel_mode);
#pragma omp for schedule(dynamic, 64) nowait
        for (std::size_t i = 0; i < streams.size(); ++i) {
            decode_one_stream(streams[i], fmt, local);
        }
#pragma omp critical
        combined.merge(local.histograms);
    }
#else
    TCallback local(pixel_mode);
    for (const auto& s : streams) {
        decode_one_stream(s, fmt, local);
    }
    combined.merge(local.histograms);
#endif

    return combined;
}

/**
 * @brief Decode a frame buffer in parallel into a combined, stream-ordered event list.
 *
 * The buffer is split into complete streams, each decoded on a worker thread into a private
 * @ref TCallback (an @ref EventRecordCallback). The per-thread records are then concatenated
 * back in stream order, so the combined list matches a serial decode. To keep the output
 * ordered, each stream index is decoded into its own callback slot rather than shared bins.
 *
 * @tparam TCallback An @ref EventRecordCallback specialization.
 * @param frames         The frame buffer.
 * @param fmt            The data format.
 * @param chip_id_filter Chip-ID enable bitmask.
 * @return The combined records over all decoded streams, in input order.
 */
template <typename TCallback>
inline std::vector<typename TCallback::Record> decode_events_parallel(std::span<const uint64_t> frames,
                                                                      const DataFormat& fmt,
                                                                      uint8_t chip_id_filter = 0b1111) {
    const auto streams = split_streams(frames, fmt.chip_type, chip_id_filter);
    // One record vector per stream slice preserves order without a post-sort.
    std::vector<std::vector<typename TCallback::Record>> per_stream(streams.size());

#ifdef _OPENMP
#pragma omp parallel for schedule(dynamic, 64)
#endif
    for (std::size_t i = 0; i < streams.size(); ++i) {
        TCallback local;
        decode_one_stream(streams[i], fmt, local);
        per_stream[i] = local.take_records();
    }

    std::vector<typename TCallback::Record> combined;
    std::size_t total = 0;
    for (const auto& v : per_stream) {
        total += v.size();
    }
    combined.reserve(total);
    for (auto& v : per_stream) {
        for (auto& r : v) {
            combined.push_back(std::move(r));
        }
    }
    return combined;
}

}  // namespace itksw::pix::endec
