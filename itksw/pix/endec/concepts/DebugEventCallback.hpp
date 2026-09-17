// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <concepts>

#include "itksw/pix/endec/DecStreamDefs.hpp"

namespace itksw::pix::endec::concepts {

template <typename T>
concept DebugEventCallback =
    requires(T t, MemStreamContext context, uint64_t token, size_t n_bits, TokenType tt, MemStreamState position) {
        { t.on_decode_begin(context) } -> std::same_as<void>;
        { t.on_decode_end() } -> std::same_as<void>;
        { t.on_token(token, n_bits, tt, position) } -> std::same_as<void>;
    };

}  // namespace itksw::pix::endec::concepts
