//! Dense hit map. Rust port of `itksw/pix/ds/HitMap.hpp`.

use crate::chip_array::ChipArray;
use crate::hit::Hit;
use crate::hit_container::HitContainer;
use crate::qcore_hit::QCoreHit;
use itksw_defs::{
    qcore_to_global, qtot_get_hit, qtot_set_hit, N_COL, N_PIXELS, N_ROW, ZERO_TOT,
};

/// The hits of an ITkPix event stored in a dense 2D array of ToT values.
///
/// A more compact alternative is [`crate::HitVec`]. ToT is stored chip-native: 0..=14 for a
/// hit, 15 (`ZERO_TOT`) for empty.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct HitMap {
    /// Per-pixel ToT values.
    pub tots: ChipArray<u16>,
}

impl Default for HitMap {
    fn default() -> Self {
        Self {
            tots: ChipArray::new(u16::from(ZERO_TOT)),
        }
    }
}

impl HitMap {
    /// Construct an empty hit map (all pixels `ZERO_TOT`).
    #[must_use]
    pub fn new() -> Self {
        Self::default()
    }

    /// Construct from a slice of [`Hit`]s.
    #[must_use]
    pub fn from_hits(hits: &[Hit]) -> Self {
        let mut m = Self::new();
        for &h in hits {
            m.set_hit_obj(h);
        }
        m
    }

    /// Construct from a slice of [`QCoreHit`]s.
    #[must_use]
    pub fn from_qcores(qcores: &[QCoreHit]) -> Self {
        let mut m = Self::new();
        for qcore in qcores {
            for col_off in 0..8 {
                for row_off in 0..2 {
                    if !qcore.has_hit(col_off, row_off) {
                        continue;
                    }
                    let (col, row) = qcore_to_global(
                        i32::from(qcore.get_qcol()),
                        i32::from(qcore.get_qrow()),
                        i32::from(col_off),
                        i32::from(row_off),
                    );
                    m.set_hit(col as u16, row as u16, u16::from(qcore.get_tot(col_off, row_off)));
                }
            }
        }
        m
    }

    /// Immutable ToT access (mirrors `operator()`).
    #[inline]
    #[must_use]
    pub fn at(&self, col: u16, row: u16) -> u16 {
        self.tots.get(col, row)
    }
}

impl HitContainer for HitMap {
    fn clear(&mut self) {
        self.tots.fill_all(u16::from(ZERO_TOT));
    }

    fn get_hit(&self, col: u16, row: u16) -> u16 {
        self.tots.get(col, row)
    }

    fn set_hit(&mut self, col: u16, row: u16, tot: u16) {
        self.tots.set(col, row, tot);
    }

    fn get_qcore(&self, qcol: u16, qrow: u16) -> u64 {
        let mut qtot = 0u64;
        for col_off in 0..8 {
            for row_off in 0..2 {
                let (col, row) =
                    qcore_to_global(i32::from(qcol), i32::from(qrow), col_off, row_off);
                let tot = self.get_hit(col as u16, row as u16);
                qtot = qtot_set_hit(qtot, col_off, row_off, tot as u8);
            }
        }
        qtot
    }

    fn set_qcore(&mut self, qcol: u16, qrow: u16, qtot: u64) {
        for col_off in 0..8 {
            for row_off in 0..2 {
                let (col, row) =
                    qcore_to_global(i32::from(qcol), i32::from(qrow), col_off, row_off);
                let tot = qtot_get_hit(qtot, col_off, row_off);
                self.set_hit(col as u16, row as u16, u16::from(tot));
            }
        }
    }

    fn iterate_hits(&self, f: &mut dyn FnMut(Hit)) {
        for col in 0..N_COL as u16 {
            for row in 0..N_ROW as u16 {
                let tot = self.get_hit(col, row);
                if tot != u16::from(ZERO_TOT) {
                    f(Hit::new(col, row, tot));
                }
            }
        }
    }

    fn to_string(&self) -> String {
        let mut parts: Vec<String> = Vec::new();
        self.iterate_hits(&mut |hit| parts.push(format!("[{},{},{}]", hit.col, hit.row, hit.tot)));
        format!("HitMap[{}]", parts.join(","))
    }

    fn count_hits(&self) -> i32 {
        let mut count = 0;
        self.iterate_hits(&mut |_| count += 1);
        count
    }

    fn occupancy(&self) -> f64 {
        f64::from(self.count_hits()) / f64::from(N_PIXELS)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn set_get_count() {
        let mut m = HitMap::new();
        assert_eq!(m.count_hits(), 0);
        m.set_hit(10, 20, 5);
        assert_eq!(m.get_hit(10, 20), 5);
        assert_eq!(m.count_hits(), 1);
    }

    #[test]
    fn qcore_roundtrip() {
        let mut m = HitMap::new();
        m.set_hit(0, 0, 3);
        m.set_hit(1, 1, 7);
        let q = m.get_qcore(0, 0);
        let mut m2 = HitMap::new();
        m2.set_qcore(0, 0, q);
        assert_eq!(m2.get_hit(0, 0), 3);
        assert_eq!(m2.get_hit(1, 1), 7);
    }
}
