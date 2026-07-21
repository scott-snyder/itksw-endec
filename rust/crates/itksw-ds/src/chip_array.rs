//! Heap-allocated per-pixel 2D array. Rust port of `itksw/pix/ds/ChipArray.hpp`.
//!
//! The C++ type is `unique_ptr<array<array<T, nCol>, nRow>>` (row-major: `values[row][col]`).
//! Here it is a boxed flat `[T; N_COL * N_ROW]` indexed as `row * N_COL + col`, which keeps
//! the 300 KB `u16` buffer off the stack while preserving indexing semantics. Row-major puts
//! the pixels of a quarter core's row adjacent in memory, so the per-qcore `add_hit` writes
//! land in the same cache line — the decode hot path.

use itksw_defs::{N_COL, N_ROW};

const LEN: usize = (N_COL * N_ROW) as usize;

/// A dense, heap-allocated value-per-pixel array.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ChipArray<T: Copy> {
    values: Box<[T; LEN]>,
}

impl<T: Copy + Default> Default for ChipArray<T> {
    fn default() -> Self {
        Self::new(T::default())
    }
}

impl<T: Copy> ChipArray<T> {
    /// Allocate a new array with every pixel set to `init`.
    #[must_use]
    pub fn new(init: T) -> Self {
        // `vec!` heap-allocates directly, avoiding a large stack temporary; the
        // `Box<[T]> -> Box<[T; LEN]>` conversion is safe and infallible because the length
        // is exactly `LEN` by construction.
        let boxed: Box<[T]> = vec![init; LEN].into_boxed_slice();
        let values: Box<[T; LEN]> = boxed
            .try_into()
            .unwrap_or_else(|_| unreachable!("vec length is LEN by construction"));
        Self { values }
    }
}

#[inline]
#[must_use]
fn flat_index(col: u16, row: u16) -> usize {
    (row as usize) * (N_COL as usize) + (col as usize)
}

impl<T: Copy> ChipArray<T> {
    /// Immutable access to pixel `(col, row)`.
    #[inline]
    #[must_use]
    pub fn get(&self, col: u16, row: u16) -> T {
        self.values[flat_index(col, row)]
    }

    /// Set pixel `(col, row)`.
    #[inline]
    pub fn set(&mut self, col: u16, row: u16, value: T) {
        self.values[flat_index(col, row)] = value;
    }

    /// Fill every pixel with `value`.
    #[inline]
    pub fn fill_all(&mut self, value: T) {
        self.values.fill(value);
    }
}
