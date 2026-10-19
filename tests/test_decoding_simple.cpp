// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.

/* Simple decoding test exec to play around and debug */

#include <cstdint>
#include <iostream>
#include <vector>

#include "itksw/pix/ds/Hit.hpp"
#include "itksw/pix/ds/HitVec.hpp"
#include "itksw/pix/endec/DecoderV2.hpp"
#include "itksw/pix/endec/callbacks/EventRecordCallback.hpp"
#include "itksw/pix/endec/intf/Errors.hpp"

namespace {

using itksw::pix::endec::ChipIDBehaviour;
using itksw::pix::endec::DecCore;
using itksw::pix::endec::DecoderV2;
using itksw::pix::endec::HitVecRecord;
using itksw::pix::endec::HitVecRecordCallback;
using itksw::pix::endec::intf::EventError;
using itksw::pix::endec::intf::Options;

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

std::ostream& operator<<(std::ostream& os, HitVecRecordCallback const& cb) {
    os << "orphan errors (" << cb.get_orphan_errors().size() << "): [";
    for (EventError const& error : cb.get_orphan_errors()) {
        os << error.to_string() << ", ";
    }
    os << "]\n";
    os << "record (" << cb.get_records().size() << "): [";
    for (auto const& record : cb.get_records()) {
        os << "\n  {" << record << '}';
    }
    os << "\n]";
    return os;
}

}  // anonymous namespace

int main(int argc, char** argv) {
    Options decoding_options{};

    std::vector<uint64_t> encoded_stream{0x0008ca64a6a9b5a5, 0x8eeca91ca4959252};

    HitVecRecordCallback cb;

    DecCore deccore(decoding_options, cb);
    deccore.initialize();
    deccore.decode(encoded_stream);
    deccore.finalize();
    std::cout << "---- DecCore\n" << cb << '\n';

    cb.clear();

    DecoderV2 decoderv2(decoding_options, cb, ChipIDBehaviour::IGNORE, 0);
    decoderv2.initialize();
    decoderv2.decode(itksw::pix::defs::frames_as_bytes(encoded_stream));
    decoderv2.finalize();
    std::cout << "---- DecoderV2\n" << cb << '\n';

    return 0;
}
