#pragma once

#include "itkpix-endec/HitVec.hpp"

#include <cstdint>

namespace itksw::itkpix::endec {

/**
 * @brief An ITkPix event (tag + hitmap)
 */
struct Event {
    /**
     * @brief The tag of the event
     */
    uint8_t tag;
    /**
     * @brief The hits the event has
     */
    HitVec hits;
    /**
     * @brief Compare to other event by value
     */
    bool operator==(const Event& other) const = default;
};

}
