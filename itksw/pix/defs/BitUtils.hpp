#pragma once

#include <cstdint>

namespace itksw::pix::defs {

// Bit-banging functions

template <typename T>
inline size_t N_bits() {
    return sizeof(T) * 8;
}

inline uint64_t mask(size_t N) {
    assert(N <= 64);
    if (N == 64) {
        return ~0;
    } else {
        return (1UL << N) - 1;
    }
}

// Mask first N bits (from LSB)
inline uint64_t mask(int N) {
    assert(N >= 0);
    return mask(static_cast<size_t>(N));
}

template <typename T>
T align_msb(T lsb, int lsb_bits) {
    return lsb << (N_bits<T>() - lsb_bits);
}

// Extract N_extract bits out of lsb-aligned other bits
// Ex. 4 out of 0x000abc -> 0xa
template <typename T>
T lsb_head(T bits, int N_bits, int N_extract) {
    assert(N_extract <= N_bits);
    int shift = N_bits - N_extract;
    return (bits >> shift) & mask(N_extract);
}

// Insert lsb-aligned bits into msb-aligned word (towards lsb)
//   0xAAAAA00000000000
// , 0x000000000000cbbb
// = 0xAAAAAcbbb0000000
// A = dest, b = insert
template <typename T>
T insert_lsb_in_msb(T dest, int dest_bits, T insert_lsb, int insert_bits) {
    int trailing_zeros = sizeof(T) * 8 - insert_bits - dest_bits;
    return dest | (insert_lsb << trailing_zeros);
}

// Extract bits from from to downto, including the positions.
// E.g. 0xaa[from=3,downto=0]=0xa
template <typename T>
inline T bit_extract(T val, size_t from, size_t downto) {
    assert(from <= N_bits<T>());
    assert(downto <= N_bits<T>());
    assert(from >= downto);
    return (val >> downto) & static_cast<T>(mask(from - downto + 1));
}

// Check if a specific bit is high
template <typename T>
inline bool bit_check(T val, size_t bit) {
    assert(bit <= N_bits<T>());
    return ((val >> bit) & 1) == 1;
}

// Sets bits from:downto to value new_val_lsb[N:0], with N of the
// appropriate size to be inserted
template <typename T>
inline T bit_set(T val, size_t from, size_t downto, T new_val_lsb) {
    assert(from <= N_bits<T>());
    assert(downto <= N_bits<T>());
    assert(from >= downto);
    size_t N = from - downto + 1;
    // clear insert position
    val = val & (~(mask(N) << downto));
    // insert
    val = val | ((new_val_lsb & mask(N)) << downto);
    return val;
}

// Flip a bit
template <typename T>
inline T bit_flip(T val, size_t idx) {
    T mask = 1UL << idx;
    return (val & (~mask)) | ((~(val & mask)) & mask);
}

}  // namespace itksw::pix::defs