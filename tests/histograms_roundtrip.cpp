// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <vector>

#include "itksw/pix/ds/FixedProbHitGen.hpp"
#include "itksw/pix/endec/Encoder.hpp"
#include "itksw/pix/endec/EncoderOptions.hpp"
#include "itksw/pix/endec/callbacks/HistogramCallback.hpp"

namespace {
size_t n = 1000;
using itksw::pix::ds::FixedProbHitGen;
using itksw::pix::ds::HitMap;
using itksw::pix::ds::PixelStorageMode;
using itksw::pix::endec::Encoder;
using itksw::pix::endec::EncoderOptions;
using itksw::pix::endec::HistogramCallback;

std::vector<HitMap> hit_maps;
using EncodedStream = std::vector<uint64_t>;
std::vector<EncodedStream> streams;
uint32_t seed = 42;
float occ = 0.2;
itksw::pix::endec::intf::Options opt;

void generate() {
    std::cout << "Generate n = " << n << " events\n";
    auto start = std::chrono::high_resolution_clock::now();
    FixedProbHitGen gen(seed, occ);
    for (std::size_t i = 0; i < n; ++i) {
        gen.apply(hit_maps[i]);
        Encoder encoder(opt, EncoderOptions{});
        encoder.initialize();
        encoder.encode(0xff, hit_maps[i]);
        encoder.finalize();
        streams.emplace_back(encoder.get_data());
    }
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> duration = end - start;
    std::cout << "Generation time: " << duration.count() << " ms\n";
}

void decode() {
    std::cout << "Decode n = " << n << " events into histograms\n";
    auto start = std::chrono::high_resolution_clock::now();
    HistogramCallback cb(PixelStorageMode::HIT_COUNT_AND_STATS);
    auto dec_core = cb.make_decoder(opt);
    dec_core->initialize();
    for (std::size_t i = 0; i < n; ++i) {
        dec_core->decode(streams[i]);
    }
    dec_core->finalize();
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> duration = end - start;
    std::cout << "Decode time: " << duration.count() << " ms\n";

    double n_bits = 0;
    for (std::size_t i = 0; i < n; ++i) {
        n_bits += static_cast<double>(streams[i].size()) * 64;
    }
    std::cout << "Number of bits: " << n_bits << "\n";
    std::cout << "Decode throughput: " << n_bits / duration.count() / 1'000'000 << " Gbps\n";

    std::cout << "Histogram summary:\n";
    std::cout << "  events: " << cb.histograms.num_events << "\n";
    std::cout << "  global hit count: " << cb.histograms.global_hit_count() << "\n";
    std::cout << "  global ToT mean: " << cb.histograms.global_tot_mean() << "\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 1 && argc < 4) {
        std::cerr << "Usage: " << argv[0] << " <Events> <Occupancy> <Seed>\n";
        return 1;
    }
    if (argc == 4) {
        n = std::atoi(argv[1]);
        occ = static_cast<float>(std::atof(argv[2]));
        seed = std::atoi(argv[3]);
    }
    std::cout << "n : " << n << "\n";
    std::cout << "occupancy : " << occ << "\n";
    std::cout << "seed : " << seed << "\n";
    hit_maps = std::vector<HitMap>(n);
    streams.clear();
    streams.reserve(n);
    generate();
    decode();
    return 0;
}
