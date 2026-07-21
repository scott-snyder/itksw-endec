//! Memory-buffer bit source for the decoder. Rust port of `endec/MemStreamProvider.hpp`.

use crate::callbacks_traits::DecStreamProvider;
use crate::errors::{EventErrorCode, MemStreamContext, MemStreamState};
use itksw_defs::{bit_extract, check_chip_id, read_header};

/// Result of an internal read.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum FetchResult {
    Okay,
    EndOfData,
}

/// Reads variable-length MSB-first tokens from a `&[u64]` buffer, skipping reserved status
/// bits and frames whose chip ID is filtered out.
pub struct MemStreamProvider<'a> {
    state: MemStreamState,
    data: &'a [u64],
    frame_size: usize,
    chip_id_filter: u8,
}

impl<'a> MemStreamProvider<'a> {
    /// Construct over `data`, with `frame_size` payload bits per frame (excluding status
    /// bits) and a chip-ID filter mask.
    #[must_use]
    pub fn new(data: &'a [u64], frame_size: usize, chip_id_filter: u8) -> Self {
        debug_assert!(frame_size > 1 && frame_size <= 64);
        Self {
            state: MemStreamState { index: 0, bit: frame_size },
            data,
            frame_size,
            chip_id_filter,
        }
    }

    /// Override the current read position (mirrors C++ `set_position`).
    pub fn set_position(&mut self, state: MemStreamState) {
        debug_assert!(state.index <= self.data.len());
        debug_assert!(state.bit <= self.frame_size);
        self.state = state;
    }

    fn check_id_mismatch(&self, index: usize) -> bool {
        if index >= self.data.len() {
            return true;
        }
        !check_chip_id(self.data[index], self.chip_id_filter)
    }

    /// Core read loop. Reads `n_bits` into `out`, updating `state`; returns the outcome and
    /// leaves `n_bits` at the number of bits *not* read on early return.
    fn read(&self, state: &mut MemStreamState, n_bits: &mut i32, out: &mut u64) -> FetchResult {
        debug_assert!(*n_bits <= 64);
        *out = 0;
        while *n_bits > 0 {
            if state.bit == 0 || self.check_id_mismatch(state.index) {
                loop {
                    if state.index + 1 >= self.data.len() {
                        return FetchResult::EndOfData;
                    }
                    state.index += 1;
                    state.bit = self.frame_size;
                    if !self.check_id_mismatch(state.index) {
                        break;
                    }
                }
            }

            let bits_to_read = (*n_bits).min(state.bit as i32);
            let top_bit = state.bit as i32 - 1;
            let bot_bit = state.bit as i32 - bits_to_read;
            let chunk = bit_extract(self.data[state.index], top_bit as usize, bot_bit as usize);
            *out = (*out << bits_to_read) | chunk;
            *n_bits -= bits_to_read;
            state.bit -= bits_to_read as usize;
        }
        FetchResult::Okay
    }
}

impl DecStreamProvider for MemStreamProvider<'_> {
    fn fetch(&mut self, n_bits: usize, out: &mut u64) -> bool {
        debug_assert!(n_bits <= 64);
        let mut n = n_bits as i32;
        let mut copy = self.state;
        let res = self.read(&mut copy, &mut n, out);
        if res == FetchResult::Okay {
            self.state = copy;
            true
        } else {
            false
        }
    }

    fn peek(&mut self, n_bits: usize, out: &mut u64, pad: bool) -> bool {
        debug_assert!(n_bits <= 64);
        let mut n = n_bits as i32;
        let mut copy = self.state;
        let res = self.read(&mut copy, &mut n, out);
        if res != FetchResult::Okay {
            if pad {
                // `n` holds the count of unread bits; shift to left-justify what we got.
                *out <<= n;
                true
            } else {
                false
            }
        } else {
            true
        }
    }

    fn reached_eos(&mut self) -> Option<EventErrorCode> {
        // Residual bits in the current frame.
        if bit_extract(self.data[self.state.index], self.state.bit, 0) != 0 {
            return Some(EventErrorCode::DataAfterEos);
        }
        // Following frames with matching chip ID must be all-zero payload.
        for idx in (self.state.index + 1)..self.data.len() {
            if read_header(self.data[idx]) == 1 && check_chip_id(self.data[idx], self.chip_id_filter) {
                break;
            }
            if bit_extract(self.data[idx], self.frame_size - 1, 0) != 0
                && check_chip_id(self.data[idx], self.chip_id_filter)
            {
                return Some(EventErrorCode::DataAfterEos);
            }
        }
        None
    }

    fn get_position(&self) -> MemStreamState {
        self.state
    }

    fn get_context(&self) -> MemStreamContext<'_> {
        MemStreamContext {
            data: self.data,
            frame_size: self.frame_size,
        }
    }
}
