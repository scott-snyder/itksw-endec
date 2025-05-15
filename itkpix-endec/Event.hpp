#pragma once

#include "itkpix-endec/HitVec.hpp"

#include <cstdint>
#include <optional>

namespace itksw::itkpix::endec {

struct EventInfo {
    uint16_t tag;
    std::optional<uint16_t> bcid;
    std::optional<uint16_t> l1id;
    bool operator==(const EventInfo& other) const = default;
};

struct Event {
    EventInfo info;
    HitVec hits;
    bool operator==(const Event& other) const = default;
};

}
