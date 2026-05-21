#pragma once

#include "itksw/pix/endec/DecStreamDefs.hpp"
#include "itksw/pix/endec/PrintUtils.hpp"

namespace itksw::pix::endec {

static inline print<true> printer;

/**
 * @brief Callback that prints the tokens of an ITkPix stream for debugging.
 */
class PrintTokenOutput : public TokenOutput {
public:
    inline ~PrintTokenOutput() override = default;

    inline void token_out(uint64_t val, size_t N, TokenType tt) override {
        uint32_t hitmap_decoded;
        uint32_t hitmap_encoded;  // declare for later
        switch (tt) {
        case TokenType::Tag:
            printer.tag(val);
            break;
        case TokenType::IntTag:
            printer.internal_tag(val);
            break;
        case TokenType::CCol:
            printer.ccol(val);
            break;
        case TokenType::QRow:
            printer.qrow(val);
            break;
        case TokenType::Hitmap:
            hitmap_encoded = val << (30 - N);  // needs to be padded to 30
            BinaryTreeLUT::decode(hitmap_encoded, hitmap_decoded);
            printer.hitmap(val, N, hitmap_decoded);
            break;
        case TokenType::ToT:
            printer.tot(val, N / 4);
            break;
        case TokenType::Ctrl:
            printer.ctrl(val);
            break;
        }
    }
};

}  // namespace itksw::pix::endec
