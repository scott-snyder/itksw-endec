//! ITkPix chip geometry constants and quarter-core iteration.
//!
//! Rust port of `itksw/pix/defs/ItkChip.hpp`.

/// Number of pixel columns in the chip.
pub const N_COL: i32 = 400;
/// Number of pixel rows in the chip.
pub const N_ROW: i32 = 384;
/// Number of pixel columns in a quarter core.
pub const N_COL_IN_CCOL: i32 = 8;
/// Number of pixel rows in a quarter core.
pub const N_ROW_IN_QROW: i32 = 2;
/// Number of quarter-core columns in the chip.
pub const N_CCOL: i32 = N_COL / N_COL_IN_CCOL;
/// Number of quarter-core rows in the chip.
pub const N_QROW: i32 = N_ROW / N_ROW_IN_QROW;
/// Total number of pixels.
pub const N_PIXELS: i32 = N_COL * N_ROW;

/// The chip type: ITkPixV1 (RD53B) or ITkPixV2 (RD53C).
///
/// The discriminant order matches the C++ `enum class ChipType { RD53B, RD53C }`.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum ChipType {
    /// ITkPixV1.
    Rd53b,
    /// ITkPixV2.
    Rd53c,
}

/// Iterate over the global pixel addresses inside one quarter core.
///
/// The traversal order (column descending, row descending within the qcore) matches the
/// C++ `ItkChip::iterate_q_core`; encoding depends on this order.
#[inline]
pub fn iterate_q_core<F: FnMut(i32, i32)>(c_col: i32, q_row: i32, mut func: F) {
    let end_col = c_col * N_COL_IN_CCOL;
    let end_row = q_row * N_ROW_IN_QROW;
    let start_col = end_col + N_COL_IN_CCOL - 1;
    let start_row = end_row + N_ROW_IN_QROW - 1;

    let mut col = start_col;
    while col >= end_col {
        let mut row = start_row;
        while row >= end_row {
            func(col, row);
            row -= 1;
        }
        col -= 1;
    }
}

/// Iterate over all quarter cores in the chip, in encoding order.
#[inline]
pub fn iterate_by_q_core<F: FnMut(i32, i32)>(mut func: F) {
    for col in 0..N_CCOL {
        for row in 0..N_QROW {
            iterate_q_core(col, row, &mut func);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn constants_match_cpp() {
        assert_eq!(N_CCOL, 50);
        assert_eq!(N_QROW, 192);
        assert_eq!(N_PIXELS, 153_600);
    }

    #[test]
    fn qcore_iteration_visits_16_pixels_in_order() {
        let mut visited = Vec::new();
        iterate_q_core(0, 0, |c, r| visited.push((c, r)));
        assert_eq!(visited.len(), 16);
        // First pixel is the top-right corner of the qcore (descending order).
        assert_eq!(visited[0], (7, 1));
        assert_eq!(*visited.last().unwrap(), (0, 0));
    }

    #[test]
    fn full_iteration_covers_all_pixels_once() {
        let mut count = 0usize;
        iterate_by_q_core(|_, _| count += 1);
        assert_eq!(count, N_PIXELS as usize);
    }
}
