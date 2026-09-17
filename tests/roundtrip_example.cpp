// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#include <chrono>
#include <cstdint>
#include <iostream>
#include <vector>

#include "itksw/pix/ds/FixedProbHitGen.hpp"
#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/endec/DecCore.hpp"
#include "itksw/pix/endec/Encoder.hpp"
#include "itksw/pix/endec/EncoderOptions.hpp"
#include "itksw/pix/endec/callbacks/EventRecordCallback.hpp"
#include "itksw/pix/endec/intf/Options.hpp"

namespace {

using itksw::pix::ds::FixedProbHitGen;
using itksw::pix::ds::HitMap;
using itksw::pix::endec::DecCore;
using itksw::pix::endec::Encoder;
using itksw::pix::endec::EncoderOptions;
using itksw::pix::endec::HitMapRecordCallback;
using itksw::pix::endec::intf::Options;

size_t n = 1000;
std::vector<HitMap> hit_maps;
HitMapRecordCallback callback;
using EncodedStream = std::vector<uint64_t>;
std::vector<EncodedStream> streams;
uint32_t seed = 42;
float occ = 0.2;
Options opt;

void generate() {
    std::cout << "Generate n = " << n << " events\n";
    auto start = std::chrono::high_resolution_clock::now();
    FixedProbHitGen gen(seed, occ);
    for (int i = 0; i < n; ++i) {
        gen.apply(hit_maps[i]);
    }
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> duration = end - start;
    std::cout << "Generation time: " << duration.count() << " ms\n";
}

void encode() {
    std::cout << "Encode n = " << n << " events\n";
    auto start = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < n; ++i) {
        Encoder encoder(opt, EncoderOptions{});
        encoder.initialize();
        encoder.encode(0xff, hit_maps[i]);
        encoder.finalize();
        // add additional word to stream
        // stream.push_back(0);
        streams.emplace_back(encoder.get_data());
    }
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> duration = end - start;
    std::cout << "Encode time: " << duration.count() << " ms\n";
    double n_bits = 0;
    for (int i = 0; i < n; ++i) {
        n_bits += static_cast<double>(streams[i].size()) * 64;
    }
    std::cout << "Number of bits: " << n_bits << '\n';
    std::cout << "Encode throughput: " << n_bits / (duration.count()) / 1'000'000 << " Gbps\n";
}
void decode() {
    std::cout << "Decode n = " << n << " events\n";
    auto start = std::chrono::high_resolution_clock::now();
    callback.clear();
    DecCore dec_core(opt, callback);
    dec_core.initialize();
    for (int i = 0; i < n; ++i) {
        // uint8_t* data = reinterpret_cast<uint8_t*>(streams[i].data());
        // size_t size = streams[i].size()*8;
        // dec_core.decode(data, size);
        dec_core.decode(streams[i]);
    }
    dec_core.finalize();
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> duration = end - start;
    std::cout << "Decode time: " << duration.count() << " ms\n";
    double n_bits = 0;
    for (int i = 0; i < n; ++i) {
        // std::cout << streams[i].size() << "\n";
        n_bits += static_cast<double>(streams[i].size()) * 64;
    }
    std::cout << "Number of bits: " << n_bits << '\n';
    std::cout << "Decode throughput: " << n_bits / (duration.count()) / 1'000'000 << " Gbps\n";
}

bool validate() {
    std::cout << "Validate n = " << n << " events\n";
    auto start = std::chrono::high_resolution_clock::now();
    bool success = true;

    const auto& output = callback.get_records();
    if (output.size() != hit_maps.size()) {
        std::cout << "Decoded " << output.size() << " hitmaps, expected " << hit_maps.size() << '\n';
        return false;
    }

    for (int i = 0; i < n; ++i) {
        // for (int col = 0; col < ItkChip::nCol; col ++) {
        //   for (int row = 0; row < ItkChip::nRow; row ++) {
        //     if (output[i](col, row) != hit_maps[i](col, row)) {
        //       std::cout << "Failing pixel (" << col << "," << row << "), exp="
        //         << hit_maps[i](col, row) << " got=" << output[i](col, row) << std::endl;
        //     }
        //   }
        // }
        if (output[i].hits != hit_maps[i]) {
            // save_hitmap_calls(hit_maps[i], "failed.txt");
            std::cout << "Validation failed for hit map #" << i << "\n";
            return false;
        }
    }
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> duration = end - start;
    std::cout << "Validation time: " << duration.count() << " ms\n";
    return success;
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
    callback.reserve(n);
    generate();
    encode();
    // for (auto& stream : streams) {
    //   for (int i = 0; i < stream.size(); i++) {
    //     stream[i] = (stream[i] >> 32) | (stream[i] << 32);
    //   }
    // }
    decode();
    bool success = validate();
    return success ? 0 : 255;
}
