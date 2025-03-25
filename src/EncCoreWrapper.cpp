#include "itkpix-endec/EncCoreWrapper.hpp"

namespace itksw::itkpix::endec {
    static_assert(itk::itkpix::endec::concepts::EncCore
        <EncCoreWrapper<itk::itkpix::endec::intf::OutputCallback>>);
}