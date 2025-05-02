#pragma once

#include "itkpix-endec/DecStreamDefs.hpp"

namespace itksw::itkpix::endec {

class PrintTokenOutput : public TokenOutput {
public:
    ~PrintTokenOutput() override = default;
    void token_out(uint64_t val, size_t N, TokenType tt) override;
};

}
