//! The `HitContainer` trait. Rust port of the `itksw::pix::ds::concepts::HitContainer`
//! concept (`itksw/pix/ds/concepts/DataFmt.hpp`).

use crate::hit::Hit;

/// Common interface implemented by hit containers such as [`crate::HitMap`] and
/// [`crate::HitVec`].
///
/// The C++ concept requires default/copy/move construction and equality; those map to the
/// `Clone + Default + PartialEq` supertraits.
pub trait HitContainer: Clone + Default + PartialEq {
    /// Clear all hits.
    fn clear(&mut self);

    /// Get the ToT at `(col, row)`, or `ZERO_TOT` if empty.
    fn get_hit(&self, col: u16, row: u16) -> u16;

    /// Set the ToT at `(col, row)`.
    fn set_hit(&mut self, col: u16, row: u16, tot: u16);

    /// Set a hit from a [`Hit`] value.
    fn set_hit_obj(&mut self, hit: Hit) {
        self.set_hit(hit.col, hit.row, hit.tot);
    }

    /// Append a hit, skipping the uniqueness/empty-ToT checks of [`set_hit`](Self::set_hit).
    ///
    /// Intended for callers (e.g. the decoder) that already guarantee each pixel is emitted at
    /// most once per event. On a sparse container this turns the per-event insert cost from
    /// O(hits^2) back into O(hits). The default forwards to [`set_hit`](Self::set_hit), which is
    /// correct and already O(1) for a dense map.
    fn append_hit(&mut self, col: u16, row: u16, tot: u16) {
        self.set_hit(col, row, tot);
    }

    /// Read the packed 16×4-bit QToT word for quarter core `(qcol, qrow)`.
    fn get_qcore(&self, qcol: u16, qrow: u16) -> u64;

    /// Write the pixels of quarter core `(qcol, qrow)` from a packed QToT word.
    fn set_qcore(&mut self, qcol: u16, qrow: u16, qtot: u64);

    /// Call `f` for every non-empty hit.
    fn iterate_hits(&self, f: &mut dyn FnMut(Hit));

    /// Human-readable representation.
    fn to_string(&self) -> String;

    /// Number of non-empty hits.
    fn count_hits(&self) -> i32;

    /// Occupancy as a fraction of total pixels.
    fn occupancy(&self) -> f64;
}
