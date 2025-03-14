#include "endec/utils.hpp"

namespace itk::itkpix::endec {

int reserved_bits(Options& options) {
    int reserved = 0;
    if (options.enable_id) {
        reserved += 2;
    }
    if (options.enable_eos) {
        reserved += 1;
    }
    return reserved;
}

}