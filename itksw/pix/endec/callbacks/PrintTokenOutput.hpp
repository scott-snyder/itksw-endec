// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cstddef>
#include <cstdint>
#include <iostream>

#include "itksw/pix/defs/PrintUtils.hpp"
#include "itksw/pix/endec/BinaryTree.hpp"
#include "itksw/pix/endec/DecStreamDefs.hpp"

namespace itksw::pix::endec {

/**
 * @brief Callback that prints the tokens of an ITkPix stream for debugging.
 */
class PrintTokenOutput {
   public:
    bool enabled = true;

    inline void on_decode_begin(MemStreamContext) {
    }

    inline void on_decode_end() {
    }

    inline void on_token(uint64_t val, size_t n, TokenType tt, MemStreamState) {
        if (!enabled) {
            return;
        }

        uint32_t hitmap_decoded;
        uint32_t hitmap_encoded;  // declare for later
        switch (tt) {
            case TokenType::TAG:
                print_token(val, 8, defs::Colors::BLUE);
                break;
            case TokenType::INT_TAG:
                print_token(val, 11, defs::Colors::BLUE);
                break;
            case TokenType::C_COL:
                print_token(val, 6, defs::Colors::YELLOW);
                break;
            case TokenType::Q_ROW:
                print_token(val, 8, defs::Colors::GREEN);
                break;
            case TokenType::HITMAP:
                hitmap_encoded = val << (30 - n);  // needs to be padded to 30
                BinaryTreeLUT::decode(hitmap_encoded, hitmap_decoded);
                print_hitmap(val, n, hitmap_decoded);
                break;
            case TokenType::TOT:
                print_tot(val, n / 4);
                break;
            case TokenType::CTRL:
                print_ctrl(val);
                break;
        }
    }

   private:
    static inline void print_token(uint64_t value, size_t length, const char* color) {
        std::cout << color;
        print_bits(value, length);
        std::cout << "(" << value << ")" << defs::Colors::RESET;
    }

    static inline void print_hitmap(uint64_t value, size_t length, uint64_t decoded) {
        std::cout << defs::Colors::RED;
        print_bits(value, length);
        std::cout << "(";
        print_bits(decoded, 16);
        std::cout << ")" << defs::Colors::RESET;
    }

    static inline void print_tot(uint64_t value, size_t length) {
        std::cout << defs::Colors::ORANGE;
        print_bits(value, length * 4);
        std::cout << "(";
        for (size_t i = 0; i < length; i++) {
            std::cout << ((value >> (i * 4)) & 0xf);
            if (i != length - 1) {
                std::cout << ",";
            }
        }
        std::cout << ")" << defs::Colors::RESET;
    }

    static inline void print_ctrl(uint64_t value) {
        std::cout << defs::Colors::CYAN;
        print_bits(value >> 1, 1);
        std::cout << defs::Colors::MAGENTA;
        print_bits(value & 1, 1);
        std::cout << defs::Colors::RESET;
    }

    static inline void print_bits(uint64_t value, size_t length) {
        for (int i = static_cast<int>(length) - 1; i >= 0; --i) {
            std::cout << ((value >> i) & 1);
        }
    }
};

}  // namespace itksw::pix::endec
