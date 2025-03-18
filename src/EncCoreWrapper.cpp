#include "endec/EncCoreWrapper.hpp"

namespace itk::itkpix::endec::codec {
    static_assert(concepts::EncCore<EncCoreWrapper<intf::OutputCallback>>);
}