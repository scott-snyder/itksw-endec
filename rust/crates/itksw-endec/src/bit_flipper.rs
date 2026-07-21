//! Random bit-error injection. Rust port of `endec/BitFlipper.hpp`.
//!
//! Uses the `rand` crate rather than C++'s `std::mt19937` + `std::geometric_distribution`, so
//! the specific flip positions differ from the C++ build (accepted trade-off).

use itksw_defs::bit_flip;
use rand::distributions::{Distribution, Uniform};
use rand::rngs::StdRng;
use rand::SeedableRng;

/// Injects bit errors at a given bit-error rate over 64-bit frames.
pub struct BitFlipper {
    seed: u64,
    rng: StdRng,
    ber: f64,
    flip_count: usize,
    bit_count: usize,
    /// Distance (in bits) to the next flip, carried across `flip` calls.
    next_flip: usize,
}

impl BitFlipper {
    /// Construct with an RNG seed and a bit-error rate in `[0, 1)`.
    #[must_use]
    pub fn new(seed: u32, bit_error_rate: f64) -> Self {
        let mut f = Self {
            seed: u64::from(seed),
            rng: StdRng::seed_from_u64(u64::from(seed)),
            ber: 0.0,
            flip_count: 0,
            bit_count: 0,
            next_flip: 0,
        };
        f.set_ber(bit_error_rate);
        f
    }

    /// Set the bit-error rate and draw the first flip distance.
    pub fn set_ber(&mut self, bit_error_rate: f64) {
        debug_assert!((0.0..1.0).contains(&bit_error_rate));
        self.ber = bit_error_rate;
        self.draw_next();
    }

    /// Flip bits in `frames` according to the BER, returning the number of frames' bits.
    pub fn flip(&mut self, frames: &mut [u64]) {
        let n_bits = frames.len() * 64;
        let mut bit_pos = 0usize;

        if self.ber == 0.0 {
            self.bit_count += n_bits;
            return;
        }

        loop {
            if self.next_flip == 0 {
                self.draw_next();
            }
            bit_pos += self.next_flip;
            if bit_pos < n_bits {
                self.flip_bit(frames, bit_pos);
                self.next_flip = 0;
            }
            if bit_pos >= n_bits {
                break;
            }
        }

        self.next_flip = bit_pos - n_bits;
        self.bit_count += n_bits;
    }

    /// Number of bits flipped so far.
    #[must_use]
    pub fn get_flip_count(&self) -> usize {
        self.flip_count
    }

    /// Number of bits processed so far.
    #[must_use]
    pub fn get_bit_count(&self) -> usize {
        self.bit_count
    }

    /// Reset the RNG to the original seed.
    pub fn reset(&mut self) {
        self.rng = StdRng::seed_from_u64(self.seed);
        self.draw_next();
    }

    fn flip_bit(&mut self, frames: &mut [u64], bit_pos: usize) {
        let bit_idx = bit_pos & 0b11_1111;
        let frame_idx = bit_pos >> 6;
        debug_assert!(frame_idx < frames.len());
        frames[frame_idx] = bit_flip(frames[frame_idx], bit_idx);
        self.flip_count += 1;
    }

    /// Draw the distance to the next flip. The C++ uses a geometric distribution; we
    /// approximate it via the inverse-CDF of the geometric distribution using a uniform
    /// sample, which is statistically equivalent.
    fn draw_next(&mut self) {
        if self.ber <= 0.0 {
            self.next_flip = usize::MAX;
            return;
        }
        let u: f64 = Uniform::new(0.0f64, 1.0f64).sample(&mut self.rng);
        // Number of failures before the first success, geometric(p): floor(ln(1-u)/ln(1-p)).
        let n = ((1.0 - u).ln() / (1.0 - self.ber).ln()).floor();
        self.next_flip = n.max(0.0) as usize;
    }
}
