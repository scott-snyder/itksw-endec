//! A single pixel hit. Rust port of `itksw/pix/ds/Hit.hpp`.

use itksw_defs::{global_to_qcore, N_QROW, ZERO_TOT};

/// A hit in an ITkPix pixel.
///
/// The ToT is stored as sent from the chip: 0..=14 for a hit, 15 (`ZERO_TOT`) for empty.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct Hit {
    /// Pixel column address.
    pub col: u16,
    /// Pixel row address.
    pub row: u16,
    /// Pixel ToT.
    pub tot: u16,
}

impl Default for Hit {
    /// Hit at `(0, 0)` with ToT 0, matching the C++ default constructor.
    fn default() -> Self {
        Self { col: 0, row: 0, tot: 0 }
    }
}

impl Hit {
    /// Construct a hit from column, row and ToT.
    #[inline]
    #[must_use]
    pub fn new(col: u16, row: u16, tot: u16) -> Self {
        Self { col, row, tot }
    }

    /// Set the ToT to that of an empty hit.
    #[inline]
    pub fn clear(&mut self) {
        self.tot = u16::from(ZERO_TOT);
    }

    /// Get the pixel column.
    #[inline]
    #[must_use]
    pub fn get_col(&self) -> u16 {
        self.col
    }

    /// Get the pixel row.
    #[inline]
    #[must_use]
    pub fn get_row(&self) -> u16 {
        self.row
    }

    /// Get the pixel ToT.
    #[inline]
    #[must_use]
    pub fn get_tot(&self) -> u16 {
        self.tot
    }

    /// Set the pixel column (debug-asserts range, as the C++ does).
    #[inline]
    pub fn set_col(&mut self, col: u16) {
        debug_assert!(i32::from(col) <= itksw_defs::N_COL - 1);
        self.col = col;
    }

    /// Set the pixel row (debug-asserts range).
    #[inline]
    pub fn set_row(&mut self, row: u16) {
        debug_assert!(i32::from(row) <= itksw_defs::N_ROW - 1);
        self.row = row;
    }

    /// Set the pixel ToT (debug-asserts `<= 15`).
    #[inline]
    pub fn set_tot(&mut self, tot: u16) {
        debug_assert!(tot <= 15);
        self.tot = tot;
    }

    /// The quarter-core index of the hit: `qcol * N_QROW + qrow`.
    #[inline]
    #[must_use]
    pub fn get_qcore_index(&self) -> usize {
        let (qcol, qrow, _, _) = global_to_qcore(i32::from(self.col), i32::from(self.row));
        debug_assert!(qcol >= 0 && qrow >= 0);
        (qcol * N_QROW + qrow) as usize
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn qcore_index() {
        // col 0, row 0 -> qcol 0, qrow 0 -> 0
        assert_eq!(Hit::new(0, 0, 1).get_qcore_index(), 0);
        // col 8 -> qcol 1, qrow 0 -> N_QROW
        assert_eq!(Hit::new(8, 0, 1).get_qcore_index(), N_QROW as usize);
    }
}
