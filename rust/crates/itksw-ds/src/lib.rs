//! `itksw-ds`: ITkPix hit-data structures (Rust port of `itksw::pix::ds`).
//!
//! Depends only on [`itksw_defs`], preserving the C++ `defs -> ds` layering.

pub mod chip_array;
pub mod chip_histograms;
pub mod histogram;
pub mod hit;
pub mod hit_container;
pub mod hit_gen;
pub mod hit_map;
pub mod hit_vec;
pub mod qcore_hit;

pub use chip_array::ChipArray;
pub use chip_histograms::{
    ChipHistograms, PixelHistogramLayout, PixelHistogramValueType, PixelStorageMode, TotStatsLayout,
};
pub use histogram::{Histogram, HistogramStatsChannels};
pub use hit::Hit;
pub use hit_container::HitContainer;
pub use hit_gen::{FixedOccHitGen, FixedProbHitGen, HitGen, HitMapViewMut};
pub use hit_map::HitMap;
pub use hit_vec::HitVec;
pub use qcore_hit::QCoreHit;

// Cross-container conversions (the C++ types have constructors from each other).

impl From<&HitVec> for HitMap {
    fn from(v: &HitVec) -> Self {
        let mut m = HitMap::new();
        for &h in &v.hits {
            m.set_hit_obj(h);
        }
        m
    }
}

impl From<&HitMap> for HitVec {
    fn from(m: &HitMap) -> Self {
        let mut v = HitVec::new();
        m.iterate_hits(&mut |h| v.add_hit(h));
        v
    }
}
