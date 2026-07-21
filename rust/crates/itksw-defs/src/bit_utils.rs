//! Bit-manipulation helpers.
//!
//! Rust port of `itksw/pix/defs/BitUtils.hpp`. The C++ versions are templated on an
//! unsigned integer type; every call site in the library instantiates them for `u64`, so
//! these functions operate on `u64` and keep the same semantics.

/// Number of bits in a `u64`.
pub const N_BITS: u32 = 64;

/// Mask of the low `n` bits (`n` in `0..=64`).
///
/// Matches the C++ `mask(size_t)`, which special-cases `n == 64` to avoid UB from a
/// 64-bit shift.
#[inline]
#[must_use]
pub fn mask(n: usize) -> u64 {
    debug_assert!(n <= 64);
    if n >= 64 {
        u64::MAX
    } else {
        (1u64 << n) - 1
    }
}

/// Shift `lsb` (holding `lsb_bits` significant bits) up so those bits become the MSBs.
#[inline]
#[must_use]
pub fn align_msb(lsb: u64, lsb_bits: i32) -> u64 {
    lsb << (N_BITS as i32 - lsb_bits)
}

/// Extract the top `n_extract` bits out of an LSB-aligned field of width `n_bits`.
///
/// Example: `lsb_head(0x0abc, 12, 4) == 0xa`.
#[inline]
#[must_use]
pub fn lsb_head(bits: u64, n_bits: i32, n_extract: i32) -> u64 {
    debug_assert!(n_extract <= n_bits);
    let shift = n_bits - n_extract;
    (bits >> shift) & mask(n_extract as usize)
}

/// Insert LSB-aligned `insert_lsb` (`insert_bits` wide) into an MSB-aligned `dest`
/// (`dest_bits` wide), placing the inserted field directly below `dest`.
#[inline]
#[must_use]
pub fn insert_lsb_in_msb(dest: u64, dest_bits: i32, insert_lsb: u64, insert_bits: i32) -> u64 {
    let trailing_zeros = 64 - insert_bits - dest_bits;
    dest | (insert_lsb << trailing_zeros)
}

/// Extract the inclusive bit range `[downto, from]` (MSB..=LSB) from `val`.
///
/// Example: `bit_extract(0xaa, 3, 0) == 0xa`.
#[inline]
#[must_use]
pub fn bit_extract(val: u64, from: usize, downto: usize) -> u64 {
    debug_assert!(from <= 64 && downto <= 64 && from >= downto);
    (val >> downto) & mask(from - downto + 1)
}

/// Set the inclusive bit range `[downto, from]` of `val` to the low bits of `new_val_lsb`.
#[inline]
#[must_use]
pub fn bit_set(val: u64, from: usize, downto: usize, new_val_lsb: u64) -> u64 {
    debug_assert!(from <= 64 && downto <= 64 && from >= downto);
    let n = from - downto + 1;
    let cleared = val & !(mask(n) << downto);
    cleared | ((new_val_lsb & mask(n)) << downto)
}

/// Return whether the bit at index `bit` is set. Rust port of `defs::bit_check`.
#[inline]
#[must_use]
pub fn bit_check(val: u64, bit: usize) -> bool {
    (val >> bit) & 1 == 1
}

/// Flip the bit at index `idx`.
#[inline]
#[must_use]
pub fn bit_flip(val: u64, idx: usize) -> u64 {
    val ^ (1u64 << idx)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn mask_edges() {
        assert_eq!(mask(0), 0);
        assert_eq!(mask(1), 0b1);
        assert_eq!(mask(4), 0xf);
        assert_eq!(mask(63), (1u64 << 63) - 1);
        assert_eq!(mask(64), u64::MAX);
    }

    #[test]
    fn extract_and_set() {
        assert_eq!(bit_extract(0xaa, 3, 0), 0xa);
        assert_eq!(bit_extract(0xaa, 7, 4), 0xa);
        assert_eq!(bit_set(0, 3, 0, 0xf), 0xf);
        assert_eq!(bit_set(0xff, 7, 4, 0x0), 0x0f);
    }

    #[test]
    fn flip_matches_cpp_semantics() {
        assert_eq!(bit_flip(0b1010, 0), 0b1011);
        assert_eq!(bit_flip(0b1010, 1), 0b1000);
    }

    #[test]
    fn lsb_head_example() {
        assert_eq!(lsb_head(0x0abc, 12, 4), 0xa);
    }
}
