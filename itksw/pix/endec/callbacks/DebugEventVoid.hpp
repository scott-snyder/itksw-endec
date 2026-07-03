#pragma once

#include "itksw/pix/endec/DecStreamDefs.hpp"

namespace itksw::pix::endec {

class DebugEventVoid {
   public:
    void on_decode_begin(MemStreamContext) {
    }

    void on_decode_end() {
    }

    void on_token(uint64_t, size_t, TokenType, MemStreamState) {
    }

};

}  // namespace itksw::pix::endec
