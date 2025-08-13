#pragma once

#include "itksw/pix/endec/DecStreamDefs.hpp"

namespace itksw::pix::endec {

/**
 * @brief Callback that prints the tokens of an ITkPix stream for debugging.
 */
class PrintTokenOutput : public TokenOutput {
 public:
  inline ~PrintTokenOutput() override = default;
  inline void token_out(uint64_t val, size_t N, TokenType tt) override;
};

}  // namespace itksw::pix::endec
#include "PrintTokenOutput.ipp"
