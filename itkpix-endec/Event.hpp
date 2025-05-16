#pragma once

#include "itkpix-endec/HitVec.hpp"

#include <cstdint>

namespace itksw::itkpix::endec {

struct Event {
    uint8_t tag;
    HitVec hits;
    bool operator==(const Event& other) const = default;
};

}
