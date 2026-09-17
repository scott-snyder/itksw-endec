// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
// Calibration-scan accumulation benchmark (reset-every-N-events, multi-thread reduce).
//
// Models the inner loop of an ITkPix calibration scan (threshold / ToT / analog scan). A scan is a
// sequence of "scan steps"; each step holds one injection setting fixed and fires a fixed number of
// triggers (here EVENTS_PER_STEP, default 100). Within a step the per-pixel hit counts accumulate
// into a WORKING map -- crucially, that map is NOT cleared between the individual events of the
// step, only at the step boundary. At the end of each step the working map is folded into a
// per-thread RESULT map and then reset for the next step.
//
// This benchmark makes two points:
//   1. THE RESET LEVER. Clearing the full N_PIXELS working map once per event (the naive pattern)
//      costs a 400x384 memset every trigger. Resetting only once per 100-event step does the same
//      memset 100x less often. Section [reset cost] measures both so the saving is explicit.
//   2. THE PARALLEL REDUCE. Scan steps are independent, so they distribute across worker threads:
//      each thread owns ONE result map and folds all the steps it processes into it (8 threads ->
//      8 maps). A final merge sums the per-thread maps into one (8 maps -> 1). Section [scaling]
//      times this decode+accumulate+fold pipeline over 1..N threads with a correctness check.
//
// Run: ./bench_calib_scan [n_events] [occupancy] [seed] [events_per_step]
//
// Note: this deliberately accumulates only per-pixel hit counts (an occupancy map), which is what a
// scan step's reduction needs, rather than the full ds::ChipHistograms carried by bench_parallel --
// the working/result maps here are exactly the calibration data product, and the small per-pixel
// footprint is what lets the reduce scale past the L3-bound FULL-histogram path.

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "itksw/pix/defs/ItkChip.hpp"
#include "itksw/pix/ds/FixedProbHitGen.hpp"
#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/endec/DecStreamDefs.hpp"
#include "itksw/pix/endec/Encoder.hpp"
#include "itksw/pix/endec/ParallelDecode.hpp"
#include "itksw/pix/endec/StreamSplit.hpp"
#include "itksw/pix/endec/concepts/EventCallback.hpp"
#include "itksw/pix/endec/intf/Errors.hpp"

#ifdef _OPENMP
#include <omp.h>
#endif

namespace {

using Clock = std::chrono::steady_clock;
using itksw::pix::defs::ChipType;
using itksw::pix::defs::ItkChip;
using itksw::pix::ds::FixedProbHitGen;
using itksw::pix::ds::HitMap;
using itksw::pix::endec::DataFormat;
using itksw::pix::endec::Encoder;
using itksw::pix::endec::EncoderOptions;
using itksw::pix::endec::ErrorContext;
using itksw::pix::endec::split_streams;
using itksw::pix::endec::concepts::EventCallback;
using itksw::pix::endec::intf::ErrorRecoveryStrategy;
using itksw::pix::endec::intf::EventError;
using itksw::pix::endec::intf::Options;

constexpr int N_COL = ItkChip::N_COL;
constexpr int N_ROW = ItkChip::N_ROW;

double ms_since(Clock::time_point t0) {
    return std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
}

// A dense per-pixel array of counters, heap-allocated so several fit in a vector cheaply.
template <typename T>
struct PixelMap {
    using ArrayType = std::array<std::array<T, N_ROW>, N_COL>;
    std::unique_ptr<ArrayType> v = std::make_unique<ArrayType>();

    T* col(int c) {
        return (*v)[c].data();
    }
    const T* col(int c) const {
        return (*v)[c].data();
    }
    void clear() {
        for (auto& row : *v) {
            row.fill(0);
        }
    }
};

using WorkingMap = PixelMap<uint32_t>;  // occupancy within one scan step
using ResultMap = PixelMap<uint64_t>;   // running total across steps (per thread, then merged)

// Fold a completed scan step's working counts into the result map, then reset the working map.
// This is the "reset every EVENTS_PER_STEP events" operation the calibration inner loop performs.
void fold_and_reset(ResultMap& result, WorkingMap& working) {
    for (int c = 0; c < N_COL; ++c) {
        uint64_t* r = result.col(c);
        uint32_t* w = working.col(c);
        for (int j = 0; j < N_ROW; ++j) {
            r[j] += w[j];
            w[j] = 0;
        }
    }
}

// Sum one result map into another (the 8-maps -> 1-map reduce).
void merge_into(ResultMap& dst, const ResultMap& src) {
    for (int c = 0; c < N_COL; ++c) {
        uint64_t* d = dst.col(c);
        const uint64_t* s = src.col(c);
        for (int j = 0; j < N_ROW; ++j) {
            d[j] += s[j];
        }
    }
}

bool maps_equal(const ResultMap& a, const ResultMap& b) {
    return *a.v == *b.v;
}

// Lightweight decoder callback: bumps the working map's per-pixel counter for each decoded hit.
// Non-virtual and inlinable (satisfies concepts::EventCallback structurally), so the accumulation
// is a single array increment on the hot path -- no reset happens here, only at step boundaries.
struct ScanStepCallback {
    WorkingMap* working = nullptr;

    void evt_init(uint8_t /*tag*/) {
    }
    void evt_next(uint8_t /*tag*/) {
    }
    void evt_done() {
    }
    void add_hit(uint16_t col, uint16_t row, uint16_t /*tot*/) const {
        ++working->col(col)[row];
    }
    void add_hmap(uint8_t /*qcol*/, uint8_t /*qrow*/, uint16_t /*hmap*/, uint64_t /*tots*/) {
    }
    void add_qcore(uint8_t /*qcol*/, uint8_t /*qrow*/, uint64_t /*qtot*/) {
    }
    ErrorRecoveryStrategy on_error(EventError /*error*/, std::optional<ErrorContext> /*ctx*/) {
        return ErrorRecoveryStrategy::CONTINUE_DECODING;
    }
};
static_assert(EventCallback<ScanStepCallback>);

void set_threads(int nt) {
#ifdef _OPENMP
    omp_set_num_threads(nt);
#else
    (void)nt;
#endif
}

std::vector<int> thread_counts(int max_threads) {
    std::vector<int> out;
    for (int nt : {1, 2, 4, 8, 16, 32}) {
        if (nt <= max_threads) out.push_back(nt);  // cppcheck-suppress[useStlAlgorithm]
    }
    if (out.empty() || out.back() != max_threads) out.push_back(max_threads);
    return out;
}

// Serial reference: accumulate every event's hits into one result map, resetting the working map
// only at each step boundary. Independent of thread count, so it is the correctness oracle.
ResultMap accumulate_serial(const std::vector<std::span<const uint64_t>>& streams, const DataFormat& fmt,
                            size_t events_per_step) {
    ResultMap result;
    WorkingMap working;
    working.clear();
    ScanStepCallback cb{&working};
    size_t in_step = 0;
    for (const auto& s : streams) {
        decode_one_stream(s, fmt, cb);
        if (++in_step == events_per_step) {
            fold_and_reset(result, working);
            in_step = 0;
        }
    }
    if (in_step != 0) {
        fold_and_reset(result, working);  // flush a trailing partial step
    }
    return result;
}

}  // namespace

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);  // unbuffered so progress shows under a pipe
    size_t n_events = 20000;
    float occ = 0.01F;
    uint32_t seed = 42;
    size_t events_per_step = 100;
    if (argc >= 2) n_events = std::stoul(argv[1]);
    if (argc >= 3) occ = std::stof(argv[2]);
    if (argc >= 4) seed = static_cast<uint32_t>(std::stoul(argv[3]));
    if (argc >= 5) events_per_step = std::stoul(argv[4]);
    if (events_per_step == 0) events_per_step = 1;

    const Options opt{.en_eos = false};
    const DataFormat fmt{.chip_type = ChipType::RD53C, .options = opt};

    // --- Build a buffer of independent single-event streams ONCE (outside all timing) ---
    // As in bench_parallel, each event is its own ES-terminated stream so streams decode
    // independently; here streams.size() == n_events, and a scan step is EVENTS_PER_STEP
    // consecutive streams.
    auto gen_t0 = Clock::now();
    FixedProbHitGen gen(seed, occ);
    std::vector<uint64_t> buffer;
    for (size_t i = 0; i < n_events; ++i) {
        HitMap hm;
        gen.apply(hm);
        Encoder encoder(opt, EncoderOptions{});
        encoder.initialize();
        encoder.encode(static_cast<uint8_t>(i & 0xFF), hm);
        encoder.finalize();
        const auto& s = encoder.get_data();
        buffer.insert(buffer.end(), s.begin(), s.end());
    }
    const double total_bits = static_cast<double>(buffer.size()) * 64.0;
    std::span<const uint64_t> frames(buffer.data(), buffer.size());
    printf("  data-gen: %.1f ms\n", ms_since(gen_t0));

    const auto streams = split_streams(frames, fmt.chip_type);
    const size_t n_streams = streams.size();
    const size_t n_steps = (n_streams + events_per_step - 1) / events_per_step;

    int max_threads = 1;
#ifdef _OPENMP
    max_threads = omp_get_max_threads();
#endif

    printf("bench_calib_scan: n_events=%zu occ=%.4f seed=%u events_per_step=%zu\n", n_events, occ, seed,
           events_per_step);
    printf("  buffer: %zu frames, %.2f Mbit, %zu streams, %zu scan steps, max_threads=%d\n\n", buffer.size(),
           total_bits / 1e6, n_streams, n_steps, max_threads);

    // --- correctness oracle ---
    const ResultMap ref = accumulate_serial(streams, fmt, events_per_step);

    // --- [reset cost] the calibration lever: reset every event vs reset every step (single thread) ---
    // Same decoded input, same result; the only difference is how often the full working map is
    // cleared. This isolates the cost the "don't reset every event" optimization removes.
    printf("RESET COST (single thread, decode+accumulate+reset)\n");
    printf("  %-22s %10s %10s\n", "reset policy", "time[ms]", "Gbps");
    double reset_each_ms = 0.0;
    double reset_step_ms = 0.0;
    {
        // reset EVERY event
        WorkingMap working;
        ResultMap result;
        ScanStepCallback cb{&working};
        auto t0 = Clock::now();
        for (const auto& s : streams) {
            working.clear();  // naive: clear the whole map before every trigger
            decode_one_stream(s, fmt, cb);
            fold_and_reset(result, working);
        }
        reset_each_ms = ms_since(t0);
        printf("  %-22s %10.2f %10.3f\n", "every event", reset_each_ms, total_bits / reset_each_ms / 1e6);
    }
    {
        // reset every EVENTS_PER_STEP events (calibration pattern)
        auto t0 = Clock::now();
        ResultMap result = accumulate_serial(streams, fmt, events_per_step);
        reset_step_ms = ms_since(t0);
        const bool ok = maps_equal(result, ref);
        printf("  %-22s %10.2f %10.3f  %s\n", "every step", reset_step_ms, total_bits / reset_step_ms / 1e6,
               ok ? "ok" : "MISMATCH");
    }
    printf("  -> resetting per step is %.2fx faster than per event\n\n", reset_each_ms / reset_step_ms);

    // --- [scaling] parallel reduce: each thread owns ONE result map, whole steps distributed ---
    printf("PARALLEL REDUCE (8 threads -> 8 result maps -> 1)\n");
    printf("  %-8s %10s %10s %8s %8s\n", "threads", "time[ms]", "Gbps", "speedup", "eff");
    double base_ms = 0.0;
    for (int nt : thread_counts(max_threads)) {
        set_threads(nt);

        auto run = [&]() {
            ResultMap combined;
#ifdef _OPENMP
#pragma omp parallel
            {
                ResultMap result;    // one result map per worker thread
                WorkingMap working;  // reused across the steps this thread owns
                ScanStepCallback cb{&working};
#pragma omp for schedule(dynamic, 8) nowait
                for (size_t step = 0; step < n_steps; ++step) {
                    working.clear();  // reset at the start of each scan step (== every EVENTS_PER_STEP events)
                    const size_t begin = step * events_per_step;
                    const size_t end = std::min(begin + events_per_step, n_streams);
                    for (size_t i = begin; i < end; ++i) {
                        decode_one_stream(streams[i], fmt, cb);
                    }
                    fold_and_reset(result, working);
                }
#pragma omp critical
                merge_into(combined, result);  // 8 maps -> 1
            }
#else
            combined = accumulate_serial(streams, fmt, events_per_step);
#endif
            return combined;
        };

        ResultMap combined = run();  // warm up
        auto t0 = Clock::now();
        combined = run();
        double ms = ms_since(t0);
        if (nt == 1) base_ms = ms;
        const bool ok = maps_equal(combined, ref);
        printf("  %-8d %10.2f %10.3f %8.2f %7.0f%%  %s\n", nt, ms, total_bits / ms / 1e6, base_ms / ms,
               (base_ms / ms) / nt * 100.0, ok ? "ok" : "MISMATCH");
    }

    return 0;
}
