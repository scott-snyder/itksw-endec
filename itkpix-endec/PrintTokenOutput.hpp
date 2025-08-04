#pragma once

#include "itkpix-endec/DecStreamDefs.hpp"

namespace itksw::itkpix::endec {

/**
 * @brief Callback that prints the tokens of an ITkPix stream for debugging.
 */
class PrintTokenOutput : public TokenOutput {
public:
    inline ~PrintTokenOutput() override = default;
    inline void token_out(uint64_t val, size_t N, TokenType tt) override;
};

}
#include "PrintTokenOutput.ipp"
