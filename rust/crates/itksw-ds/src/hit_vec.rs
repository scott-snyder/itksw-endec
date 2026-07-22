//! Sparse hit vector. Rust port of `itksw/pix/ds/HitVec.hpp`.

use crate::hit::Hit;
use crate::hit_container::HitContainer;
use itksw_defs::{iterate_qtot, qcore_to_global, qtot_set_hit, N_PIXELS, QCORE_ZERO_TOT, ZERO_TOT};

/// A set of hits with at most one hit per pixel and no empty hits.
///
/// A more compact alternative to [`crate::HitMap`]. Equality is set-like (order-independent),
/// matching the C++ `operator==`.
#[derive(Debug, Clone, Default)]
pub struct HitVec {
    /// The stored hits.
    pub hits: Vec<Hit>,
}

impl HitVec {
    /// Construct an empty hit vector.
    #[must_use]
    pub fn new() -> Self {
        Self::default()
    }

    /// Construct from a slice of hits (applying dedup / `ZERO_TOT` skipping).
    #[must_use]
    pub fn from_hits(hits: &[Hit]) -> Self {
        let mut v = Self::new();
        for &h in hits {
            v.add_hit(h);
        }
        v
    }

    /// Add a hit, skipping empty ToT and duplicates (matches C++ `add_hit`).
    pub fn add_hit(&mut self, hit: Hit) {
        if hit.get_tot() != u16::from(ZERO_TOT) && !self.hits.contains(&hit) {
            self.hits.push(hit);
        }
    }

    /// Add a hit from coordinates.
    #[inline]
    pub fn add_hit_coords(&mut self, col: u16, row: u16, tot: u16) {
        self.add_hit(Hit::new(col, row, tot));
    }

    /// Append a hit unconditionally, skipping the empty-ToT and O(n) duplicate scan of
    /// [`add_hit`](Self::add_hit).
    ///
    /// Intended for hot paths (e.g. the decoder) that already guarantee each pixel is emitted at
    /// most once per event, turning per-event insert from O(hits^2) back into O(hits).
    #[inline]
    pub fn append_hit_coords(&mut self, col: u16, row: u16, tot: u16) {
        self.hits.push(Hit::new(col, row, tot));
    }

    /// Add all hits of a quarter core from a packed QToT word.
    pub fn add_qcore(&mut self, qcol: u16, qrow: u16, qtot: u64) {
        iterate_qtot(qtot, |qcol_off, qrow_off, tot| {
            self.add_hit(Hit::new(
                qcol + qcol_off as u16,
                qrow + qrow_off as u16,
                u16::from(tot),
            ));
        });
    }

    /// Reorder hits by quarter-core index — required before encoding to avoid
    /// `QROW_ORDER_ERROR`.
    pub fn reorder_by_qcore(&mut self) {
        self.hits.sort_by_key(Hit::get_qcore_index);
    }

    /// Are all of `other`'s hits present here by address and ToT?
    fn contains_all(&self, other: &HitVec) -> bool {
        other
            .hits
            .iter()
            .all(|h| self.get_hit(h.col, h.row) == h.tot)
    }
}

impl PartialEq for HitVec {
    fn eq(&self, other: &Self) -> bool {
        self.contains_all(other) && other.contains_all(self)
    }
}

impl Eq for HitVec {}

impl HitContainer for HitVec {
    fn clear(&mut self) {
        self.hits.clear();
    }

    fn get_hit(&self, col: u16, row: u16) -> u16 {
        self.hits
            .iter()
            .find(|h| h.col == col && h.row == row)
            .map_or(u16::from(ZERO_TOT), Hit::get_tot)
    }

    fn set_hit(&mut self, col: u16, row: u16, tot: u16) {
        self.add_hit_coords(col, row, tot);
    }

    fn append_hit(&mut self, col: u16, row: u16, tot: u16) {
        self.append_hit_coords(col, row, tot);
    }

    fn get_qcore(&self, qcol: u16, qrow: u16) -> u64 {
        let mut qtot = QCORE_ZERO_TOT;
        for col_off in 0..8 {
            for row_off in 0..2 {
                let (col, row) =
                    qcore_to_global(i32::from(qcol), i32::from(qrow), col_off, row_off);
                qtot = qtot_set_hit(qtot, col_off, row_off, self.get_hit(col as u16, row as u16) as u8);
            }
        }
        qtot
    }

    fn set_qcore(&mut self, qcol: u16, qrow: u16, qtot: u64) {
        self.add_qcore(qcol, qrow, qtot);
    }

    fn iterate_hits(&self, f: &mut dyn FnMut(Hit)) {
        for &h in &self.hits {
            f(h);
        }
    }

    fn to_string(&self) -> String {
        let parts: Vec<String> = self
            .hits
            .iter()
            .map(|h| format!("[{},{},{}]", h.col, h.row, h.tot))
            .collect();
        format!("HitVec[{}]", parts.join(","))
    }

    fn count_hits(&self) -> i32 {
        self.hits.len() as i32
    }

    fn occupancy(&self) -> f64 {
        self.hits.len() as f64 / f64::from(N_PIXELS)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn dedup_and_skip_empty() {
        let mut v = HitVec::new();
        v.add_hit(Hit::new(1, 2, 3));
        v.add_hit(Hit::new(1, 2, 3)); // duplicate
        v.add_hit(Hit::new(5, 5, u16::from(ZERO_TOT))); // empty
        assert_eq!(v.count_hits(), 1);
    }

    #[test]
    fn set_like_equality() {
        let a = HitVec::from_hits(&[Hit::new(1, 1, 2), Hit::new(3, 3, 4)]);
        let b = HitVec::from_hits(&[Hit::new(3, 3, 4), Hit::new(1, 1, 2)]);
        assert_eq!(a, b);
    }
}
