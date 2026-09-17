// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
/*
 * Throughput benchmark for raw decoding
 */

// #define DATADEBUG

#include <chrono>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "itksw/pix/endec/DecoderV2.hpp"
#include "tests/TxtFileReader.hpp"

#ifdef DATADEBUG
#include "itksw/pix/endec/callbacks/PrintDebugEventCallback.hpp"
#else
#include "itksw/pix/endec/callbacks/NoopEventCallback.hpp"
#endif

namespace {

using clock = std::chrono::steady_clock;
using itksw::pix::endec::ChipIDBehaviour;
using itksw::pix::endec::DecoderV2;
using itksw::pix::endec::intf::Options;
#ifdef DATADEBUG
using itksw::pix::endec::PrintDebugEventCallback;
#else
using itksw::pix::endec::NoopEventCallback;
#endif

void usage(std::string_view exec_name) {
    std::cout << "usage: " << exec_name << " {data file path}\n";
}

double decoding_loops(unsigned const nb_loops, auto& decoder, std::vector<uint64_t>& encoded_streams) {
    clock::time_point start_ts = clock::now();
    for (unsigned i = 0; i < nb_loops; ++i) {
        decoder.initialize();
        decoder.decode(itksw::pix::defs::frames_as_bytes(encoded_streams));
        decoder.finalize();
    }
    clock::time_point end_ts = clock::now();
    auto dur_s = std::chrono::duration<double>(end_ts - start_ts);
    return dur_s.count();
}

}  // anonymous namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "missing argument\n";
        usage(argv[0]);
        return -1;
    }
    std::string const filepath = argv[1];

    std::cout << "loading data from file " << filepath << '\n';
    std::vector<uint64_t> encoded_streams = read_data_from_txt(filepath);
    std::cout << "loaded data: " << encoded_streams.size() * 8 << " B\n";

    Options opt{.en_eos = false};

#ifdef DATADEBUG
    PrintDebugEventCallback cb;
    DecoderV2 decoder(opt, cb, ChipIDBehaviour::IGNORE, 0, cb);
    decoder.initialize();
    decoder.decode(itksw::pix::defs::frames_as_bytes(encoded_streams));
    decoder.finalize();
#else
    NoopEventCallback cb;
    DecoderV2 decoder(opt, cb, ChipIDBehaviour::IGNORE, 0);

    // Decode a few times to preload whatever needs to be and get a first estimate
    // of how long it takes
    std::cout << "warm up, " << std::flush;
    double const dur1_s = decoding_loops(1, decoder, encoded_streams);
    // how many times to do it to run for ~10 s
    auto const nb_loops = static_cast<unsigned>(10 / dur1_s);
    std::cout << "cb "
              << "events: " << cb.nb_events_ << ", "
              << "hits: " << cb.nb_hits_ << ", "
              << "hmaps: " << cb.nb_hmaps_ << ", "
              << "qcores: " << cb.nb_qcores_ << ". ";
    std::cout << "1 loop took " << dur1_s << " s, now running " << nb_loops << " loops.\n";

    double const dur_s = decoding_loops(nb_loops, decoder, encoded_streams);

    std::cout << "decoded " << filepath << " data " << nb_loops << " times: " << encoded_streams.size() * 8 * nb_loops
              << " B in " << dur_s << " s\n"
              << "  throughput: " << encoded_streams.size() * 8.L * nb_loops / dur_s << " B/s\n"
              << "  latency: " << 1000L * dur_s / nb_loops << " ms/evt\n";
#endif

    return 0;
}
