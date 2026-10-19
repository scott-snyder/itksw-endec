// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
/*
 * Tests that DecCore and DecoderV2 produce the same output
 * Uses .txt file as input
 */

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "itksw/pix/ds/Hit.hpp"
#include "itksw/pix/endec/DecoderV2.hpp"
#include "itksw/pix/endec/callbacks/EventRecordCallback.hpp"
#include "itksw/pix/endec/intf/Errors.hpp"
#include "tests/TxtFileReader.hpp"

namespace {

using itksw::pix::endec::ChipIDBehaviour;
using itksw::pix::endec::DecCore;
using itksw::pix::endec::DecoderV2;
using itksw::pix::endec::HitVecRecord;
using itksw::pix::endec::HitVecRecordCallback;
using itksw::pix::endec::intf::EventError;
using itksw::pix::endec::intf::Options;

void usage(std::string_view exec_name) {
    std::cout << "usage: " << exec_name << " {data file path}\n";
}

bool operator==(HitVecRecord const& lhs, HitVecRecord const& rhs) {
    if (lhs.id != rhs.id) return false;
    if (lhs.tag != rhs.tag) return false;
    if (lhs.hits != rhs.hits) return false;
    if (lhs.errors.size() != rhs.errors.size()) return false;
    for (size_t i = 0; i < lhs.errors.size(); ++i) {
        if (lhs.errors[i].code != rhs.errors[i].code) return false;
        if (lhs.errors[i].qcol != rhs.errors[i].qcol) return false;
        if (lhs.errors[i].qrow != rhs.errors[i].qrow) return false;
    }
    return true;
}

std::ostream& operator<<(std::ostream& os, HitVecRecord const& rec) {
    os << "id: " << static_cast<unsigned>(rec.id) << ", tag: " << static_cast<unsigned>(rec.tag) << ", hits ("
       << rec.hits.hits.size() << "): [";
    for (itksw::pix::ds::Hit const& hit : rec.hits.hits) {
        std::cout << "{" << hit.col << ", " << hit.row << ", " << hit.tot << "}, ";
    }
    os << "], errors (" << rec.errors.size() << "): [";
    for (EventError const& error : rec.errors) {
        std::cout << error.to_string() << ", ";
    }
    os << ']';
    return os;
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

    Options decoding_options{.en_eos = false};

    HitVecRecordCallback deccore_cb;
    DecCore deccore(decoding_options, deccore_cb);
    deccore.initialize();
    deccore.decode(encoded_streams);
    deccore.finalize();

    HitVecRecordCallback decoderv2_cb;
    DecoderV2 decoderv2(decoding_options, decoderv2_cb, ChipIDBehaviour::IGNORE, 0);
    decoderv2.initialize();
    decoderv2.decode(itksw::pix::defs::frames_as_bytes(encoded_streams));
    decoderv2.finalize();

    if (deccore_cb.get_records().size() != decoderv2_cb.get_records().size()) {
        std::cout << "size mismatch: "
                  << "deccore: " << deccore_cb.get_records().size() << ", "
                  << "decoderv2: " << decoderv2_cb.get_records().size() << '\n';
        return 1;
    }

    bool err = false;
    for (size_t i = 0; i < deccore_cb.get_records().size(); ++i) {
        if (deccore_cb.get_records()[i] != decoderv2_cb.get_records()[i]) {
            std::cout << "record mismtach at " << i << ":\n"
                      << "decore record:    " << deccore_cb.get_records()[i] << '\n'
                      << "decoderv2 record: " << decoderv2_cb.get_records()[i] << '\n';
            err = true;
        }
    }

    if (err) {
        return 1;
    } else {
        std::cout << "outputs match\n";
        return 0;
    }
}
