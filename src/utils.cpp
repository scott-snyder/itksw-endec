#include "endec/utils.hpp"

namespace itk::itkpix::endec {

int reserved_bits(Options& options) {
    int reserved = 0;
    if (options.en_chip_id) {
        reserved += 2;
    }
    if (options.en_eos) {
        reserved += 1;
    }
    return reserved;
}

}