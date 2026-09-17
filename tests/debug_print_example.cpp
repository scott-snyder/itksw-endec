// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#include <cstdint>
#include <iostream>
#include <vector>

#include "itksw/pix/defs/ChipUtils.hpp"
#include "itksw/pix/ds/Hit.hpp"
#include "itksw/pix/endec/BitFlipper.hpp"
#include "itksw/pix/endec/DecodeBuffer.hpp"
#include "itksw/pix/endec/DecoderV2.hpp"
#include "itksw/pix/endec/Encoder.hpp"
#include "itksw/pix/endec/EncoderOptions.hpp"
#include "itksw/pix/endec/callbacks/PrintDebugEventCallback.hpp"
#include "itksw/pix/endec/intf/Options.hpp"

namespace {
using itksw::pix::defs::frames_as_bytes;
using itksw::pix::ds::Hit;
using itksw::pix::endec::BitFlipper;
using itksw::pix::endec::ChipIDBehaviour;
using itksw::pix::endec::DecoderV2;
using itksw::pix::endec::Encoder;
using itksw::pix::endec::EncoderOptions;
using itksw::pix::endec::PrintDebugEventCallback;
using itksw::pix::endec::intf::Options;
}  // namespace

int main() {
    Options opt{.en_chip_id = true, .en_eos = false};
    std::vector<Hit> hits = {
        {13, 9, 1}, {36, 71, 4}, {144, 128, 7}, {257, 319, 3}, {385, 381, 12},
    };

    Encoder encoder(opt, EncoderOptions{.chip_id = 0});
    encoder.initialize();
    encoder.encode(0x42, hits);
    encoder.finalize();

    std::cout << "Decoded token annotations:\n";
    PrintDebugEventCallback cb;
    DecoderV2<PrintDebugEventCallback, PrintDebugEventCallback> decoder(opt, cb, ChipIDBehaviour::FILTER, 0, cb);
    decoder.initialize();
    std::vector<uint64_t> frames = encoder.get_data();
    BitFlipper flip(0, 0.1);
    flip.flip(frames);
    decoder.decode(frames_as_bytes(frames));
    decoder.finalize();

    return 0;
}
