//! Random hit/pattern generators. Rust port of `itksw/pix/ds/HitGen.hpp`,
//! `FixedOccHitGen.hpp`, `FixedProbHitGen.hpp`.
//!
//! Note: these use the `rand` crate rather than C++'s `std::mt19937` + distributions, so the
//! specific generated patterns differ from the C++ build (this was an accepted trade-off —
//! encode/decode roundtrip correctness does not depend on it).

use crate::hit_container::HitContainer;
use crate::hit_map::HitMap;
use crate::hit_vec::HitVec;
use itksw_defs::{iterate_by_q_core, N_PIXELS};
use rand::rngs::StdRng;
use rand::{Rng, SeedableRng};

/// A mutable view over either a [`HitMap`] or a [`HitVec`], mirroring the C++ `HitMapView`
/// runtime-polymorphism adapter used by the generators.
pub enum HitMapViewMut<'a> {
    /// A dense hit map.
    Map(&'a mut HitMap),
    /// A sparse hit vector.
    Vec(&'a mut HitVec),
}

impl HitMapViewMut<'_> {
    /// Clear the underlying container.
    pub fn clear(&mut self) {
        match self {
            HitMapViewMut::Map(m) => m.clear(),
            HitMapViewMut::Vec(v) => v.clear(),
        }
    }

    /// Set a hit in the underlying container.
    pub fn set_hit(&mut self, col: u16, row: u16, tot: u16) {
        match self {
            HitMapViewMut::Map(m) => m.set_hit(col, row, tot),
            HitMapViewMut::Vec(v) => v.set_hit(col, row, tot),
        }
    }

    /// Get a hit from the underlying container.
    #[must_use]
    pub fn get_hit(&self, col: u16, row: u16) -> u16 {
        match self {
            HitMapViewMut::Map(m) => m.get_hit(col, row),
            HitMapViewMut::Vec(v) => v.get_hit(col, row),
        }
    }
}

/// A hit/pattern generator.
pub trait HitGen {
    /// Generate the next event into the given view.
    fn gen_next(&mut self, view: &mut HitMapViewMut<'_>) -> bool;

    /// Reset the RNG to the original seed.
    fn reset(&mut self);

    /// Generate the next event into a [`HitVec`].
    fn apply_vec(&mut self, vec: &mut HitVec) -> bool {
        let mut view = HitMapViewMut::Vec(vec);
        self.gen_next(&mut view)
    }

    /// Generate the next event into a [`HitMap`].
    fn apply_map(&mut self, map: &mut HitMap) -> bool {
        let mut view = HitMapViewMut::Map(map);
        self.gen_next(&mut view)
    }
}

/// A generator placing exactly `occupancy` random hits per event.
pub struct FixedOccHitGen {
    seed: u64,
    rng: StdRng,
    occupancy: i32,
}

impl FixedOccHitGen {
    /// Construct with an RNG seed and a per-event hit count.
    #[must_use]
    pub fn new(seed: u32, occupancy: i32) -> Self {
        debug_assert!(occupancy <= N_PIXELS / 2);
        Self {
            seed: u64::from(seed),
            rng: StdRng::seed_from_u64(u64::from(seed)),
            occupancy,
        }
    }
}

impl HitGen for FixedOccHitGen {
    fn gen_next(&mut self, view: &mut HitMapViewMut<'_>) -> bool {
        view.clear();
        let mut placed = 0;
        while placed < self.occupancy {
            let col = self.rng.gen_range(0..itksw_defs::N_COL) as u16;
            let row = self.rng.gen_range(0..itksw_defs::N_ROW) as u16;
            if view.get_hit(col, row) != u16::from(itksw_defs::ZERO_TOT) {
                continue; // retry on collision
            }
            let tot: u16 = self.rng.gen_range(0..=14);
            view.set_hit(col, row, tot);
            placed += 1;
        }
        true
    }

    fn reset(&mut self) {
        self.rng = StdRng::seed_from_u64(self.seed);
    }
}

/// A generator where each pixel is hit with a fixed probability.
pub struct FixedProbHitGen {
    seed: u64,
    rng: StdRng,
    /// Probability scaled to parts-per-million, matching the C++ integer comparison.
    occupancy: i32,
}

impl FixedProbHitGen {
    /// Construct with an RNG seed and a per-pixel hit probability in `[0, 1]`.
    #[must_use]
    pub fn new(seed: u32, occupancy: f32) -> Self {
        Self {
            seed: u64::from(seed),
            rng: StdRng::seed_from_u64(u64::from(seed)),
            occupancy: (occupancy * 1_000_000.0) as i32,
        }
    }
}

impl HitGen for FixedProbHitGen {
    fn gen_next(&mut self, view: &mut HitMapViewMut<'_>) -> bool {
        view.clear();
        let occupancy = self.occupancy;
        let rng = &mut self.rng;
        let mut hits: Vec<(u16, u16, u16)> = Vec::new();
        iterate_by_q_core(|col, row| {
            let hit_prob: i32 = rng.gen_range(0..=1_000_000);
            if hit_prob < occupancy {
                let tot: u16 = rng.gen_range(0..=14);
                hits.push((col as u16, row as u16, tot));
            }
        });
        for (col, row, tot) in hits {
            view.set_hit(col, row, tot);
        }
        true
    }

    fn reset(&mut self) {
        self.rng = StdRng::seed_from_u64(self.seed);
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn fixed_occ_places_exact_count() {
        let mut gen = FixedOccHitGen::new(42, 100);
        let mut m = HitMap::new();
        gen.apply_map(&mut m);
        assert_eq!(m.count_hits(), 100);
    }

    #[test]
    fn fixed_prob_reset_is_reproducible() {
        let mut gen = FixedProbHitGen::new(7, 0.1);
        let mut a = HitVec::new();
        gen.apply_vec(&mut a);
        gen.reset();
        let mut b = HitVec::new();
        gen.apply_vec(&mut b);
        assert_eq!(a, b);
    }
}
