// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cassert>
#include <cstddef>
#include <cstdint>

namespace itksw::pix::defs {

// Bit-banging functions

template <typename T>
inline size_t n_bits() {
    return sizeof(T) * 8;
}

inline uint64_t mask(size_t n) {
    assert(n <= 64);
    if (n == 64) {
        return ~0;
    }
    return (1UL << n) - 1;
}

// Mask first n bits (from LSB)
inline uint64_t mask(int n) {
    assert(n >= 0);
    return mask(static_cast<size_t>(n));
}

template <typename T>
T align_msb(T lsb, int lsb_bits) {
    return lsb << (n_bits<T>() - lsb_bits);
}

// Extract n_extract bits out of lsb-aligned other bits
// Ex. 4 out of 0x000abc -> 0xa
template <typename T>
T lsb_head(T bits, int n_bits, int n_extract) {
    assert(n_extract <= n_bits);
    int shift = n_bits - n_extract;
    return (bits >> shift) & mask(n_extract);
}

// Insert lsb-aligned bits into msb-aligned word (towards lsb)
//   0xAAAAA00000000000
// , 0x000000000000cbbb
// = 0xAAAAAcbbb0000000
// A = dest, b = insert
template <typename T>
T insert_lsb_in_msb(T dest, int dest_bits, T insert_lsb, int insert_bits) {
    int trailing_zeros = (sizeof(T) * 8) - insert_bits - dest_bits;
    return dest | (insert_lsb << trailing_zeros);
}

// Extract bits from from to downto, including the positions.
// E.g. 0xaa[from=3,downto=0]=0xa
template <typename T>
inline T bit_extract(T val, size_t from, size_t downto) {
    assert(from <= n_bits<T>());
    assert(downto <= n_bits<T>());
    assert(from >= downto);
    return (val >> downto) & static_cast<T>(mask(from - downto + 1));
}

// Check if a specific bit is high
template <typename T>
inline bool bit_check(T val, size_t bit) {
    assert(bit <= n_bits<T>());
    return ((val >> bit) & 1) == 1;
}

// Sets bits from:downto to value new_val_lsb[N:0], with N of the
// appropriate size to be inserted
template <typename T>
inline T bit_set(T val, size_t from, size_t downto, T new_val_lsb) {
    assert(from <= n_bits<T>());
    assert(downto <= n_bits<T>());
    assert(from >= downto);
    size_t n = from - downto + 1;
    // clear insert position
    val = val & (~(mask(n) << downto));
    // insert
    val = val | ((new_val_lsb & mask(n)) << downto);
    return val;
}

// Flip a bit
template <typename T>
inline T bit_flip(T val, size_t idx) {
    T mask = 1UL << idx;
    return (val & (~mask)) | ((~(val & mask)) & mask);
}

}  // namespace itksw::pix::defs
