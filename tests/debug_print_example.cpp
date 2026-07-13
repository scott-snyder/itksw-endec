#include <cstdint>
#include <iostream>
#include <vector>

#include "itksw/pix/defs/ChipUtils.hpp"
#include "itksw/pix/ds/Hit.hpp"
#include "itksw/pix/endec/BitFlipper.hpp"
#include "itksw/pix/endec/DecoderV2.hpp"
#include "itksw/pix/endec/Encoder.hpp"
#include "itksw/pix/endec/callbacks/PrintDebugEventCallback.hpp"

using namespace itksw::pix::defs;   // NOLINT(google-build-using-namespace)
using namespace itksw::pix::ds;     // NOLINT(google-build-using-namespace)
using namespace itksw::pix::endec;  // NOLINT(google-build-using-namespace)

int main() {
    intf::Options opt{.en_chip_id = true, .en_eos = false};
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
