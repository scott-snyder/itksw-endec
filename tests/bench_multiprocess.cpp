// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
// Multiprocess histogram-decode benchmark (fork + shared memory).
//
// Demonstrates the true-multiprocess reduction path for histograms, contrasted with the threaded
// merge. Because ds::ChipHistograms is fully additive and serializes to a flat uint32 array
// (ChipHistograms::flatten_into / accumulate_from), a worker process can decode its shard
// independently and hand back only that flat array; the parent sums the per-worker arrays. This
// is exactly the shape an MPI_Reduce(MPI_SUM) or a socket-based worker pool would use -- here the
// transport is a shared mmap region, one flat slot per worker.
//
// Event lists are deliberately NOT done multiprocess: every hit would have to cross the process
// boundary, which is why that output favors threads (see bench_parallel).
//
// Run: ./bench_multiprocess [n_streams] [occupancy] [seed] [n_procs] [pixel_mode]

#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

#ifdef _OPENMP
#include <omp.h>
#endif

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <span>
#include <string>
#include <vector>

#include "itksw/pix/ds/ChipHistograms.hpp"
#include "itksw/pix/ds/FixedProbHitGen.hpp"
#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/endec/Encoder.hpp"
#include "itksw/pix/endec/ParallelDecode.hpp"
#include "itksw/pix/endec/StreamSplit.hpp"
#include "itksw/pix/endec/callbacks/HistogramCallback.hpp"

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
using itksw::pix::endec::split_streams;
using itksw::pix::endec::intf::Options;

double ms_since(Clock::time_point t0) {
    return std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
}

PixelStorageMode parse_mode(const char* m) {
    std::string s = m;
    if (s == "hit_count") return PixelStorageMode::HIT_COUNT;
    if (s == "stats") return PixelStorageMode::HIT_COUNT_AND_STATS;
    return PixelStorageMode::FULL;
}

// Decode a contiguous subrange of stream slices into a private histogram.
ChipHistograms decode_range(const std::vector<std::span<const uint64_t>>& streams, size_t begin, size_t end,
                            const DataFormat& fmt, PixelStorageMode mode) {
    HistogramCallback cb(mode);
    for (size_t i = begin; i < end; ++i) {
        decode_one_stream(streams[i], fmt, cb);
    }
    return cb.histograms;
}

}  // namespace

int main(int argc, char** argv) {
    size_t n_streams = 20000;
    float occ = 0.01F;
    uint32_t seed = 42;
    int n_procs = 8;
    PixelStorageMode pmode = PixelStorageMode::FULL;
    if (argc >= 2) n_streams = std::stoul(argv[1]);
    if (argc >= 3) occ = std::stof(argv[2]);
    if (argc >= 4) seed = static_cast<uint32_t>(std::stoul(argv[3]));
    if (argc >= 5) n_procs = std::stoi(argv[4]);
    if (argc >= 6) pmode = parse_mode(argv[5]);

    const Options opt{.en_eos = false};
    const DataFormat fmt{.chip_type = ChipType::RD53C, .options = opt};

    // --- Build the buffer of independent streams once ---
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

    const auto streams = split_streams(frames, fmt.chip_type);
    const size_t n = streams.size();

    // Flat-buffer geometry (same for every worker, fixed by the storage mode).
    ChipHistograms probe(pmode);
    const size_t flat = probe.flat_size();

    printf("bench_multiprocess: n_streams=%zu occ=%.4f seed=%u n_procs=%d\n", n_streams, occ, seed, n_procs);
    printf("  buffer: %zu frames, %.2f Mbit, %zu streams, flat_size=%zu u32 (%.2f MB/worker)\n\n", buffer.size(),
           total_bits / 1e6, n, flat, static_cast<double>(flat) * 4.0 / 1e6);

    // --- Threaded reference for the same data (using existing OpenMP path) ---
#ifdef _OPENMP
    const int n_threads = omp_get_max_threads();
#else
    const int n_threads = 1;
#endif
    double threads_gbps = 0.0;
    {
        auto t0 = Clock::now();
        auto combined = decode_histograms_parallel<HistogramCallback>(frames, fmt, pmode);
        double ms = ms_since(t0);
        threads_gbps = total_bits / ms / 1e6;
        printf("[threads/OpenMP] %8.2f ms  %8.3f Gbps  (%u events, %d threads)\n", ms, threads_gbps,
               combined.num_events, n_threads);
    }

    // --- Multiprocess: shared mmap holds one flat slot per worker + a num_events slot ---
    using CountType = ChipHistograms::CountType;
    const size_t slot = flat + 1;  // +1 to also pass num_events back
    const size_t shm_words = slot * static_cast<size_t>(n_procs);
    void* shm = mmap(nullptr, shm_words * sizeof(CountType), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (shm == MAP_FAILED) {
        perror("mmap");
        return 1;
    }
    auto* shared = static_cast<CountType*>(shm);
    std::memset(shared, 0, shm_words * sizeof(CountType));

    auto t0 = Clock::now();
    double fork_decode_ms = 0.0;
    for (int p = 0; p < n_procs; ++p) {
        pid_t pid = fork();
        if (pid == 0) {
            // child: decode its shard, flatten into its slot, exit
            const size_t begin = n * static_cast<size_t>(p) / static_cast<size_t>(n_procs);
            const size_t end = n * static_cast<size_t>(p + 1) / static_cast<size_t>(n_procs);
            ChipHistograms part = decode_range(streams, begin, end, fmt, pmode);
            CountType* my_slot = shared + (slot * static_cast<size_t>(p));
            part.flatten_into(my_slot);
            my_slot[flat] = part.num_events;
            _exit(0);
        }
        if (pid < 0) {
            perror("fork");
            return 1;
        }
    }
    for (int p = 0; p < n_procs; ++p) {
        int status = 0;
        wait(&status);
    }
    fork_decode_ms = ms_since(t0);

    // parent: sum the per-worker flat arrays (the "combine" step)
    auto t_reduce = Clock::now();
    ChipHistograms combined(pmode);
    for (int p = 0; p < n_procs; ++p) {
        const CountType* my_slot = shared + (slot * static_cast<size_t>(p));
        combined.accumulate_from(my_slot);
        combined.num_events += my_slot[flat];
    }
    double reduce_ms = ms_since(t_reduce);

    const double mp_ms = fork_decode_ms + reduce_ms;
    const double mp_gbps = total_bits / mp_ms / 1e6;
    printf("[multiprocess  ] %8.2f ms  %8.3f Gbps  (%u events, %d procs)\n", mp_ms, mp_gbps, combined.num_events,
           n_procs);
    printf("    fork+decode+flatten: %.2f ms   parent reduce (sum %d flat arrays): %.2f ms\n", fork_decode_ms, n_procs,
           reduce_ms);
    printf("    IPC volume: %d x %.2f MB = %.2f MB through shared memory\n", n_procs,
           static_cast<double>(flat) * 4.0 / 1e6, static_cast<double>(shm_words) * 4.0 / 1e6);

    printf("\ntotal throughput: multiprocess %.3f Gbps (%d procs)   threads %.3f Gbps (%d threads)\n", mp_gbps, n_procs,
           threads_gbps, n_threads);

    munmap(shm, shm_words * sizeof(CountType));
    return 0;
}
