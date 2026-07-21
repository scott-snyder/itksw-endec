//! The 16 pixels of one quarter core. Rust port of `itksw/pix/ds/QCoreHit.hpp`.

use crate::hit::Hit;
use itksw_defs::{
    global_to_qcore, hitmap_from_qtot, qcore_offset_to_index, qtot_get_hit, qtot_set_hit,
    QCORE_ZERO_TOT, ZERO_TOT,
};

/// Stores both the raw 16×4-bit QToT payload and an explicit hitmap, so it can represent
/// the usual non-inclusive qcore layout and error cases where a hit with ToT 0xf must be
/// retained.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct QCoreHit {
    /// Quarter-core column.
    pub qcol: u16,
    /// Quarter-core row.
    pub qrow: u16,
    /// Packed 16×4-bit ToT payload.
    pub qtot: u64,
    /// Explicit hitmap of valid pixels.
    pub hitmap: u16,
}

impl Default for QCoreHit {
    /// Invalid qcore (`qcol == qrow == u16::MAX`, empty payload), matching the C++ default
    /// constructor which stores `-1` in the unsigned fields.
    fn default() -> Self {
        Self {
            qcol: u16::MAX,
            qrow: u16::MAX,
            qtot: QCORE_ZERO_TOT,
            hitmap: 0,
        }
    }
}

impl QCoreHit {
    /// Construct from `(qcol, qrow, qtot)`, deriving the hitmap from the payload.
    #[inline]
    #[must_use]
    pub fn from_qtot(qcol: u16, qrow: u16, qtot: u64) -> Self {
        Self {
            qcol,
            qrow,
            qtot,
            hitmap: hitmap_from_qtot(qtot),
        }
    }

    /// Construct with an explicit hitmap.
    #[inline]
    #[must_use]
    pub fn with_hitmap(qcol: u16, qrow: u16, qtot: u64, hitmap: u16) -> Self {
        Self { qcol, qrow, qtot, hitmap }
    }

    /// Construct from a single [`Hit`].
    #[inline]
    #[must_use]
    pub fn from_hit(hit: Hit) -> Self {
        let (qcol, qrow, qcol_off, qrow_off) =
            global_to_qcore(i32::from(hit.col), i32::from(hit.row));
        Self {
            qcol: qcol as u16,
            qrow: qrow as u16,
            qtot: qtot_set_hit(QCORE_ZERO_TOT, qcol_off, qrow_off, hit.tot as u8),
            hitmap: 1 << qcore_offset_to_index(qcol_off, qrow_off),
        }
    }

    /// Does this qcore contain global address `(col, row)` by location?
    #[inline]
    #[must_use]
    pub fn contains(&self, col: u16, row: u16) -> bool {
        let (qcol, qrow, _, _) = global_to_qcore(i32::from(col), i32::from(row));
        qcol == i32::from(self.qcol) && qrow == i32::from(self.qrow)
    }

    /// Apply a hit if it belongs to this qcore. Returns whether it was applied.
    pub fn set_hit(&mut self, col: u16, row: u16, tot: u8) -> bool {
        if self.contains(col, row) {
            let (_, _, qcol_off, qrow_off) = global_to_qcore(i32::from(col), i32::from(row));
            self.qtot = qtot_set_hit(self.qtot, qcol_off, qrow_off, tot);
            self.hitmap |= 1 << qcore_offset_to_index(qcol_off, qrow_off);
            true
        } else {
            false
        }
    }

    /// Apply a hit non-inclusively: a `ZERO_TOT` clears the location instead.
    pub fn set_hit_noninclusive(&mut self, col: u16, row: u16, tot: u8) -> bool {
        if tot == ZERO_TOT {
            self.clear_hit(col, row)
        } else {
            self.set_hit(col, row, tot)
        }
    }

    /// Apply a [`Hit`] to this qcore.
    #[inline]
    pub fn set_hit_obj(&mut self, hit: Hit) -> bool {
        self.set_hit(hit.col, hit.row, hit.tot as u8)
    }

    /// Clear the location if it belongs to this qcore. Returns whether it was cleared.
    pub fn clear_hit(&mut self, col: u16, row: u16) -> bool {
        if self.contains(col, row) {
            let (_, _, qcol_off, qrow_off) = global_to_qcore(i32::from(col), i32::from(row));
            self.qtot = qtot_set_hit(self.qtot, qcol_off, qrow_off, ZERO_TOT);
            self.hitmap &= !(1 << qcore_offset_to_index(qcol_off, qrow_off));
            true
        } else {
            false
        }
    }

    /// ToT at an offset within the qcore.
    #[inline]
    #[must_use]
    pub fn get_tot(&self, qcol_off: u16, qrow_off: u16) -> u8 {
        qtot_get_hit(self.qtot, i32::from(qcol_off), i32::from(qrow_off))
    }

    /// Whether a qcore offset stores a hit.
    #[inline]
    #[must_use]
    pub fn has_hit(&self, qcol_off: u16, qrow_off: u16) -> bool {
        let index = qcore_offset_to_index(i32::from(qcol_off), i32::from(qrow_off));
        ((self.hitmap >> index) & 1) == 1
    }

    /// Clear the payload and hitmap.
    #[inline]
    pub fn clear(&mut self) {
        self.qtot = QCORE_ZERO_TOT;
        self.hitmap = 0;
    }

    /// Whether the qcore has no hits.
    #[inline]
    #[must_use]
    pub fn is_empty(&self) -> bool {
        self.qtot == QCORE_ZERO_TOT && self.hitmap == 0
    }

    /// Quarter-core column.
    #[inline]
    #[must_use]
    pub fn get_qcol(&self) -> u16 {
        self.qcol
    }

    /// Quarter-core row.
    #[inline]
    #[must_use]
    pub fn get_qrow(&self) -> u16 {
        self.qrow
    }

    /// Packed QToT payload.
    #[inline]
    #[must_use]
    pub fn get_qtot(&self) -> u64 {
        self.qtot
    }

    /// Explicit hitmap.
    #[inline]
    #[must_use]
    pub fn get_hitmap(&self) -> u16 {
        self.hitmap
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn from_hit_and_has_hit() {
        let q = QCoreHit::from_hit(Hit::new(3, 1, 5));
        // col 3 -> qcol 0, qcol_off 3; row 1 -> qrow 0, qrow_off 1
        assert_eq!(q.qcol, 0);
        assert_eq!(q.qrow, 0);
        assert!(q.has_hit(3, 1));
        assert_eq!(q.get_tot(3, 1), 5);
    }

    #[test]
    fn accumulate_hits() {
        let mut q = QCoreHit::from_hit(Hit::new(0, 0, 2));
        assert!(q.set_hit(1, 0, 4));
        assert!(q.has_hit(0, 0));
        assert!(q.has_hit(1, 0));
        // A location in another qcore is rejected.
        assert!(!q.set_hit(8, 0, 1));
    }
}
