// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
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
