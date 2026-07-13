#define CATCH_CONFIG_MAIN

#include <iostream>
#include <vector>

#include "catch2/catch_test_macros.hpp"
#include "itksw/pix/ds/FixedOccHitGen.hpp"
#include "itksw/pix/ds/HitVec.hpp"
#include "itksw/pix/endec/BitFlipper.hpp"
#include "itksw/pix/endec/DecCore.hpp"
#include "itksw/pix/endec/Encoder.hpp"
#include "itksw/pix/endec/callbacks/EventRecordCallback.hpp"
#include "itksw/pix/endec/intf/Options.hpp"

using namespace itksw::pix::endec;        // NOLINT(google-build-using-namespace)
using namespace itksw::pix::endec::intf;  // NOLINT(google-build-using-namespace)
using namespace itksw::pix::ds;           // NOLINT(google-build-using-namespace)

namespace {
void perform_bitflip_test(int n, int occ, double ber, Options opt, EncoderOptions enc_opt) {
    std::vector<HitVec> vecs;
    FixedOccHitGen gen(0, occ);
    for (int i = 0; i < n; i++) {
        HitVec vec;
        HitMapView view(vec);
        gen.gen_next(view);
        vecs.emplace_back(vec);
    }

    std::vector<uint64_t> data;
    for (int i = 0; i < n; i++) {
        auto enc = Encoder(opt, enc_opt);
        enc.initialize();
        enc.encode(0, vecs[i]);
        enc.finalize();
        data.insert(data.end(), enc.get_data().begin(), enc.get_data().end());
    }

    std::cout << "Encoded " << n << " hitmaps into " << data.size() << " frames" << std::endl;

    auto flipper = BitFlipper(10, ber);
    flipper.flip(data);
    std::cout << "Flipped " << flipper.get_flip_count() << "/" << flipper.get_bit_count() << " bits" << std::endl;
    std::cout << "Expected " << ber * flipper.get_bit_count() << "/" << flipper.get_bit_count() << " bits" << std::endl;
    std::cout << "Data ptr " << data.data() << std::endl;

    // for (int i = 0; i < data.size(); i++) {
    //   std::cout << "[" << i << "] " << std::hex << std::setw(16) << data[i] << std::endl;
    // }

    HitVecRecordCallback cb;
    auto dec = itksw::pix::endec::DecCore(opt, cb);
    dec.initialize();
    dec.decode(data);
    dec.finalize();

    std::cout << "Decoded " << cb.get_records().size() << " events" << std::endl;
    std::cout << "Found " << cb.get_orphan_errors().size() << " orphan errors" << std::endl;
}

}  // namespace

TEST_CASE("Bitflip", "[Codec]") {
    Options opt;
    EncoderOptions enc_opt;
    perform_bitflip_test(10000, 100, 1e-3, opt, enc_opt);
    // REQUIRE(!writer.has_errors());  // check errors
}
