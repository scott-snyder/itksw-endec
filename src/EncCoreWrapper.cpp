#include "itkpix-endec/EncCoreWrapper.hpp"

namespace itksw::itkpix::endec {
    static_assert(concepts::EncCore<EncCoreWrapper<intf::OutputCallback>>);
}