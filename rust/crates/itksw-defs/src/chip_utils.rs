//! Chip-format helpers: frame headers, end-of-stream search, and coordinate/QToT math.
//!
//! Rust port of `itksw/pix/defs/ChipUtils.hpp`.

use crate::bit_utils::bit_extract;
use crate::itk_chip::{N_COL_IN_CCOL, N_ROW_IN_QROW};

/// ToT value marking an empty pixel (no hit).
pub const ZERO_TOT: u8 = 0xf;
/// QToT value for a fully empty quarter core (all 16 nibbles = 0xf).
pub const QCORE_ZERO_TOT: u64 = u64::MAX;

/// Read the 2-bit chip ID (frame bits 62..=61).
#[inline]
#[must_use]
pub fn read_chip_id(frame: u64) -> u8 {
    bit_extract(frame, 62, 61) as u8
}

/// Is this frame's chip ID enabled by `allowed_mask` (bit N = chip ID N allowed)?
#[inline]
#[must_use]
pub fn check_chip_id(frame: u64, allowed_mask: u8) -> bool {
    ((allowed_mask >> read_chip_id(frame)) & 1) == 1
}

/// Read the NS/ES marker bit (frame bit 63).
#[inline]
#[must_use]
pub fn read_header(frame: u64) -> u8 {
    bit_extract(frame, 63, 63) as u8
}

/// Find the index of the next end-of-stream at/after `start_index` for RD53B (NS on the
/// *following* word). Returns `None` if no end is found.
#[must_use]
pub fn find_eos_rd53b(
    buffer: &[u64],
    start_index: usize,
    chip_id_mask: u8,
) -> Option<usize> {
    debug_assert!(start_index < buffer.len());
    let mut cur_index = start_index;
    while cur_index + 1 < buffer.len() {
        let next_word = buffer[cur_index + 1];
        if read_header(next_word) == 1 && check_chip_id(next_word, chip_id_mask) {
            return Some(cur_index);
        }
        cur_index += 1;
    }
    None
}

/// Find the index of the next end-of-stream at/after `start_index` for RD53C (ES on the
/// *current* word, consuming a following all-zero filler frame). Returns `None` otherwise.
#[must_use]
pub fn find_eos_rd53c(
    buffer: &[u64],
    start_index: usize,
    chip_id_mask: u8,
) -> Option<usize> {
    debug_assert!(start_index < buffer.len());
    let mut cur_index = start_index;
    while cur_index < buffer.len() {
        let cur_word = buffer[cur_index];
        if read_header(cur_word) == 1 && check_chip_id(cur_word, chip_id_mask) {
            // Potential filler frame.
            if cur_index + 1 < buffer.len() && buffer[cur_index + 1] == 0 {
                return Some(cur_index + 1);
            }
            return Some(cur_index);
        }
        cur_index += 1;
    }
    None
}

/// Global `(col, row)` to `(qcol, qrow, qcol_off, qrow_off)`.
#[inline]
#[must_use]
pub fn global_to_qcore(col: i32, row: i32) -> (i32, i32, i32, i32) {
    (
        col / N_COL_IN_CCOL,
        row / N_ROW_IN_QROW,
        col % N_COL_IN_CCOL,
        row % N_ROW_IN_QROW,
    )
}

/// `(qcol, qrow, qcol_off, qrow_off)` to global `(col, row)`.
#[inline]
#[must_use]
pub fn qcore_to_global(qcol: i32, qrow: i32, qcol_off: i32, qrow_off: i32) -> (i32, i32) {
    (
        qcol * N_COL_IN_CCOL + qcol_off,
        qrow * N_ROW_IN_QROW + qrow_off,
    )
}

/// QCore offset `(qcol_off, qrow_off)` to the 0..16 index used for hitmaps and QToT.
#[inline]
#[must_use]
pub fn qcore_offset_to_index(qcol_off: i32, qrow_off: i32) -> i32 {
    qcol_off + qrow_off * N_COL_IN_CCOL
}

/// Inverse of [`qcore_offset_to_index`]: index to `(qcol_off, qrow_off)`.
#[inline]
#[must_use]
pub fn qcore_index_to_offset(index: i32) -> (i32, i32) {
    (index % N_COL_IN_CCOL, index / N_COL_IN_CCOL)
}

/// Set the 4-bit ToT nibble for a qcore offset within a packed QToT word.
#[inline]
#[must_use]
pub fn qtot_set_hit(qtot: u64, col_off: i32, row_off: i32, tot: u8) -> u64 {
    let index_shift = qcore_offset_to_index(col_off, row_off) * 4;
    let cleared = qtot & !(0xfu64 << index_shift);
    cleared | ((u64::from(tot) & 0xf) << index_shift)
}

/// Read the 4-bit ToT nibble for a qcore offset from a packed QToT word.
#[inline]
#[must_use]
pub fn qtot_get_hit(qtot: u64, col_off: i32, row_off: i32) -> u8 {
    ((qtot >> (qcore_offset_to_index(col_off, row_off) * 4)) & 0xf) as u8
}

/// Derive a 16-bit hitmap from a QToT word (bit set where the nibble != 0xf).
#[inline]
#[must_use]
pub fn hitmap_from_qtot(qtot: u64) -> u16 {
    let mut result = 0u16;
    for i in 0..16 {
        let (col_off, row_off) = qcore_index_to_offset(i);
        if qtot_get_hit(qtot, col_off, row_off) != ZERO_TOT {
            result |= 1 << i;
        }
    }
    result
}

/// Call `fn` with `(col_off, row_off)` for each set bit of `hitmap`.
#[inline]
pub fn iterate_hitmap<F: FnMut(i32, i32)>(hitmap: u16, mut func: F) {
    for i in 0..16 {
        if ((hitmap >> i) & 1) == 1 {
            let (col_off, row_off) = qcore_index_to_offset(i);
            func(col_off, row_off);
        }
    }
}

/// Call `fn` with `(col_off, row_off, tot)` for every qcore offset (including empties).
#[inline]
pub fn iterate_qtot<F: FnMut(i32, i32, u8)>(qtot: u64, mut func: F) {
    for i in 0..16 {
        let (col_off, row_off) = qcore_index_to_offset(i);
        let tot = qtot_get_hit(qtot, col_off, row_off);
        func(col_off, row_off, tot);
    }
}

/// Count set bits in a 16-bit hitmap.
#[inline]
#[must_use]
pub fn hitmap_count_hits(hitmap: u16) -> i32 {
    hitmap.count_ones() as i32
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn coordinate_roundtrip() {
        for col in [0, 7, 8, 399] {
            for row in [0, 1, 2, 383] {
                let (qcol, qrow, co, ro) = global_to_qcore(col, row);
                assert_eq!(qcore_to_global(qcol, qrow, co, ro), (col, row));
            }
        }
    }

    #[test]
    fn qtot_set_get() {
        let q = qtot_set_hit(QCORE_ZERO_TOT, 3, 1, 7);
        assert_eq!(qtot_get_hit(q, 3, 1), 7);
        assert_eq!(qtot_get_hit(q, 0, 0), ZERO_TOT);
    }

    #[test]
    fn hitmap_from_qtot_and_count() {
        let q = qtot_set_hit(QCORE_ZERO_TOT, 0, 0, 3);
        let q = qtot_set_hit(q, 1, 0, 5);
        let hm = hitmap_from_qtot(q);
        assert_eq!(hitmap_count_hits(hm), 2);
        assert_eq!(hm & 0b11, 0b11);
    }

    #[test]
    fn header_and_chip_id() {
        let frame = (1u64 << 63) | (0b10u64 << 61);
        assert_eq!(read_header(frame), 1);
        assert_eq!(read_chip_id(frame), 0b10);
        assert!(check_chip_id(frame, 0b0100));
        assert!(!check_chip_id(frame, 0b0001));
    }

    #[test]
    fn eos_rd53c_consumes_filler() {
        let buf = [0u64, (1u64 << 63), 0u64];
        assert_eq!(find_eos_rd53c(&buf, 0, 0b1111), Some(2));
    }
}
