#pragma once

#include "itkpix-endec/DecStreamDefs.hpp"

namespace itksw::itkpix::endec {

class PrintTokenOutput : public TokenOutput {
public:
    ~PrintTokenOutput() = default;
    void token_out(uint64_t val, int N, TokenType tt) override;
};

}
