#include <cassert>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <span>
#include <vector>

#include "itksw/pix/ds/FixedProbHitGen.hpp"
#include "itksw/pix/endec/DecoderV2.hpp"
#include "itksw/pix/endec/Encoder.hpp"
#include "itksw/pix/endec/EncoderOptions.hpp"
#include "itksw/pix/endec/callbacks/EventRecordCallback.hpp"

using namespace itksw::pix::endec;  // NOLINT(google-build-using-namespace)
using namespace itksw::pix::ds;     // NOLINT(google-build-using-namespace)

namespace {
size_t n = 1000;
std::vector<HitMap> hit_maps;
HitMapRecordCallback callback;
using EncodedStream = std::vector<uint64_t>;
std::vector<EncodedStream> streams;
uint32_t seed = 42;
double occ = 0.2;
intf::Options opt{.en_eos = false};

std::span<uint8_t> as_bytes(EncodedStream& stream) {
    return {
        reinterpret_cast<uint8_t*>(stream.data()),
        stream.size() * sizeof(uint64_t),
    };
}

void generate() {
    // generate and encode events
    std::cout << "Generate n = " << n << " events\n";
    auto start = std::chrono::high_resolution_clock::now();
    FixedProbHitGen gen(seed, occ);
    for (int i = 0; i < n; ++i) {
        gen.apply(hit_maps[i]);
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
    std::cout << "Generation time: " << duration.count() << " ms\n";
}
void decode() {
    std::cout << "Decode n = " << n << " events\n";
    auto start = std::chrono::high_resolution_clock::now();
    callback.clear();
    DecoderV2 dec_core(opt, callback, ChipIDBehaviour::FILTER, 0);
    dec_core.initialize();
    for (int i = 0; i < n; ++i) {
        dec_core.decode(as_bytes(streams[i]));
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
    std::cout << "Number of bits: " << n_bits << std::endl;
    std::cout << "Decode throughput: " << n_bits / (duration.count()) / 1'000'000 << " Gbps\n";
}

bool validate() {
    std::cout << "Validate n = " << n << " events\n";
    auto start = std::chrono::high_resolution_clock::now();
    bool success = true;

    const auto& output = callback.get_records();
    if (output.size() != hit_maps.size()) {
        std::cout << "Decoded " << output.size() << " hitmaps, expected " << hit_maps.size() << std::endl;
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
            success = false;
        }
    }
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> duration = end - start;
    std::cout << "Validation time: " << duration.count() << " ms\n";
    return success;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 1 and argc < 4) {
        std::cerr << "Usage: " << argv[0] << " <Events> <Occupancy> <Seed>\n";
        return 1;
    }
    if (argc == 4) {
        n = std::atoi(argv[1]);
        occ = std::atof(argv[2]);
        seed = std::atoi(argv[3]);
    }
    std::cout << "n : " << n << "\n";
    std::cout << "occupancy : " << occ << "\n";
    std::cout << "seed : " << seed << "\n";
    hit_maps = std::vector<HitMap>(n);
    callback.reserve(n);
    generate();
    // for (auto& stream : streams) {
    //   for (int i = 0; i < stream.size(); i++) {
    //     stream[i] = (stream[i] >> 32) | (stream[i] << 32);
    //   }
    // }
    decode();
    bool success = validate();
    return success ? 0 : 255;
}
