#include "itkpix-endec/DecCore.hpp"
#include "itkpix-endec/interface/endec.hpp"

namespace itksw::itkpix::endec {

DecCore::DecCore(Options opt, EventCallback& cb)
    : opt_(opt), cb_(cb) {}

void DecCore::initialize() {

}

void DecCore::finalize() {

}

void DecCore::decode(uint64_t data) {

}

void DecCore::decode(const std::span<const uint8_t> buff) {

}

void DecCore::decode(const std::span<const uint64_t> buff64) {

}

static_assert(itk::itkpix::endec::concepts::DecCore<DecCore>);

}