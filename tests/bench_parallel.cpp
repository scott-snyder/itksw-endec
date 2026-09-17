// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
// Throughput benchmark for parallel (OpenMP) stream decoding.
//
// Builds a large buffer of independent, fully-recognized RD53C streams once, then measures the
// throughput of each pipeline step in isolation:
//   1. split        - the serial ES/NS boundary scan (split_streams)
//   2. decode       - per-stream decode, serial baseline vs. 1..N threads
//   3. merge/concat  - the reduction step (histogram sum vs. event-list concat)
//   4. end-to-end   - split + parallel decode + reduce combined
//
// For each thread count it prints wall time, Gbps, speedup vs. the serial baseline, and parallel
// efficiency, separately for the histogram output (reduce = ds::ChipHistograms::merge) and the
// event-list output (reduce = ordered concat of EventRecords).
//
// Run: ./bench_parallel [n_streams] [occupancy] [seed] [pixel_mode: full|stats|hit_count]
//
// Notes on scaling (observed on a single-socket 8-core+HT, 1 NUMA node, 16 MB shared L3):
//   - Event-list output scales near-linearly to the physical core count.
//   - FULL-mode histograms are memory-bandwidth bound: each worker owns an ~11.6 MB per-pixel
//     array, so two of them already exceed the shared L3 and scaling stalls near 2.5x. The lever
//     is the pixel storage mode (hit_count scales far better), NOT more workers. On a single NUMA
//     node there is no local-allocation / pinning lever; thread affinity (OMP_PLACES=cores) was
//     measured to be neutral. On a multi-socket box, first-touch NUMA-local allocation of each
//     worker's array would matter -- untested here.
//   - Past the physical core count, hyperthread oversubscription regresses every path; cap worker
//     count at the number of physical cores.

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <span>
#include <string>
#include <vector>

#include "itksw/pix/defs/ItkChip.hpp"
#include "itksw/pix/ds/ChipHistograms.hpp"
#include "itksw/pix/ds/FixedProbHitGen.hpp"
#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/endec/DataFormat.hpp"
#include "itksw/pix/endec/Encoder.hpp"
#include "itksw/pix/endec/EncoderOptions.hpp"
#include "itksw/pix/endec/ParallelDecode.hpp"
#include "itksw/pix/endec/StreamSplit.hpp"
#include "itksw/pix/endec/callbacks/EventRecordCallback.hpp"
#include "itksw/pix/endec/callbacks/HistogramCallback.hpp"
#include "itksw/pix/endec/intf/Options.hpp"

#ifdef _OPENMP
#include <omp.h>
#endif

namespace {

using Clock = std::chrono::steady_clock;
using itksw::pix::defs::ChipType;
using itksw::pix::ds::ChipHistograms;
using itksw::pix::ds::FixedProbHitGen;
using itksw::pix::ds::HitMap;
using itksw::pix::ds::PixelStorageMode;
using itksw::pix::endec::DataFormat;
using itksw::pix::endec::Encoder;
using itksw::pix::endec::EncoderOptions;
using itksw::pix::endec::HistogramCallback;
using itksw::pix::endec::HitVecRecordCallback;
using itksw::pix::endec::split_streams;
using itksw::pix::endec::intf::Options;

double ms_since(Clock::time_point t0) {
    return std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
}

// Serial decode of all streams into one HistogramCallback (baseline / correctness reference).
ChipHistograms decode_histograms_serial(std::span<const uint64_t> frames, const DataFormat& fmt,
                                        PixelStorageMode mode) {
    const auto streams = split_streams(frames, fmt.chip_type);
    HistogramCallback cb(mode);
    for (const auto& s : streams) {
        decode_one_stream(s, fmt, cb);
    }
    return cb.histograms;
}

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

void print_row(int nt, double ms, double total_bits, double base_ms, const char* tail) {
    printf("  %-8d %10.2f %10.3f %8.2f %7.0f%%  %s\n", nt, ms, total_bits / ms / 1e6, base_ms / ms,
           (base_ms / ms) / nt * 100.0, tail);
}

}  // namespace

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);  // unbuffered so progress shows under a pipe
    size_t n_streams = 20000;
    float occ = 0.01F;
    uint32_t seed = 42;
    PixelStorageMode pmode = PixelStorageMode::FULL;
    if (argc >= 2) n_streams = std::stoul(argv[1]);
    if (argc >= 3) occ = std::stof(argv[2]);
    if (argc >= 4) seed = static_cast<uint32_t>(std::stoul(argv[3]));
    if (argc >= 5) {
        std::string m = argv[4];
        if (m == "hit_count")
            pmode = PixelStorageMode::HIT_COUNT;
        else if (m == "stats")
            pmode = PixelStorageMode::HIT_COUNT_AND_STATS;
        else
            pmode = PixelStorageMode::FULL;
    }

    const Options opt{.en_eos = false};
    const DataFormat fmt{.chip_type = ChipType::RD53C, .options = opt};

    // --- Build a large buffer of independent streams ONCE (outside all timing) ---
    // Each event is encoded as its OWN ES-terminated stream (fresh initialize/finalize), so the
    // buffer is a concatenation of independently-decodable streams. A single Encoder session
    // would instead pack every event into one stream via internal tags, which share decoder
    // state and cannot be decoded in parallel -- not what we want to measure here.
    auto gen_t0 = Clock::now();
    FixedProbHitGen gen(seed, occ);
    std::vector<uint64_t> buffer;
    for (size_t i = 0; i < n_streams; ++i) {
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

    int max_threads = 1;
#ifdef _OPENMP
    max_threads = omp_get_max_threads();
#endif

    const char* pmode_name = "full";
    if (pmode == PixelStorageMode::HIT_COUNT) {
        pmode_name = "hit_count";
    } else if (pmode == PixelStorageMode::HIT_COUNT_AND_STATS) {
        pmode_name = "stats";
    }
    printf("bench_parallel: n_streams=%zu occ=%.4f seed=%u pixel_mode=%s\n", n_streams, occ, seed, pmode_name);
    printf("  buffer: %zu frames, %.2f Mbit, max_threads=%d\n\n", buffer.size(), total_bits / 1e6, max_threads);

    // --- 1. split (serial boundary scan) ---
    {
        auto t0 = Clock::now();
        auto streams = split_streams(frames, fmt.chip_type);
        double ms = ms_since(t0);
        printf("[split ] %8.2f ms  %8.3f Gbps  (%zu streams found)\n\n", ms, total_bits / ms / 1e6, streams.size());
    }

    // --- reference result for correctness ---
    const ChipHistograms ref = decode_histograms_serial(frames, fmt, pmode);

    // --- 2+3. decode + reduce, histogram output, scaling over thread counts ---
    printf("HISTOGRAM output (reduce = ChipHistograms::merge)\n");
    printf("  %-8s %10s %10s %8s %8s\n", "threads", "time[ms]", "Gbps", "speedup", "eff");
    double base_ms_h = 0.0;
    for (int nt : thread_counts(max_threads)) {
        set_threads(nt);
        // warm up once, then measure
        auto combined = decode_histograms_parallel<HistogramCallback>(frames, fmt, pmode);
        static_cast<void>(combined);  // make cppcheck happy
        auto t0 = Clock::now();
        combined = decode_histograms_parallel<HistogramCallback>(frames, fmt, pmode);
        double ms = ms_since(t0);
        if (nt == 1) base_ms_h = ms;
        const bool ok = (combined.num_events == ref.num_events) && (combined.pixel_hists == ref.pixel_hists) &&
                        (combined.global_tot_stats == ref.global_tot_stats) && (combined.tot_dist == ref.tot_dist) &&
                        (combined.tag_dist == ref.tag_dist);
        print_row(nt, ms, total_bits, base_ms_h, ok ? "ok" : "MISMATCH");
    }

    // --- isolate the merge cost alone: decode into per-thread histos, then time only the merge ---
    {
        set_threads(max_threads);
        std::vector<ChipHistograms> parts;
        parts.reserve(static_cast<size_t>(max_threads));
        for (int i = 0; i < max_threads; ++i) parts.emplace_back(pmode);
        auto t0 = Clock::now();
        ChipHistograms combined(pmode);
        for (const auto& p : parts) combined.merge(p);
        double ms = ms_since(t0);
        printf("  merge-only (%d partials): %.3f ms\n\n", max_threads, ms);
    }

    // --- 2+3. decode + reduce, event-list output ---
    printf("EVENT-LIST output (reduce = ordered concat)\n");
    printf("  %-8s %10s %10s %8s %8s\n", "threads", "time[ms]", "Gbps", "speedup", "eff");
    double base_ms_e = 0.0;
    for (int nt : thread_counts(max_threads)) {
        set_threads(nt);
        // warm up
        auto recs = decode_events_parallel<HitVecRecordCallback>(frames, fmt);
        static_cast<void>(recs);  // make cppcheck happy
        auto t0 = Clock::now();
        recs = decode_events_parallel<HitVecRecordCallback>(frames, fmt);
        double ms = ms_since(t0);
        if (nt == 1) base_ms_e = ms;
        std::array<char, 32> tail;
        snprintf(tail.begin(), tail.size(), "(%zu records)", recs.size());
        print_row(nt, ms, total_bits, base_ms_e, tail.data());
    }

    return 0;
}
