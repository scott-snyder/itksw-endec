//! Bit source over already-filtered frames. Rust port of `endec/MemStreamProvider2.hpp`.
//!
//! Unlike [`crate::mem_stream::MemStreamProvider`], this provider does not filter frames by
//! chip ID — the caller (the `DecoderV1`/`DecoderV2` copy step) has already extracted the
//! frames belonging to a single event, so reading is a straight walk over the words.

use crate::callbacks_traits::DecStreamProvider;
use crate::errors::{EventErrorCode, MemStreamContext, MemStreamState};
use itksw_defs::{bit_extract, read_header};

/// Result of an internal read.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum FetchResult {
    Okay,
    EndOfData,
}

/// Reads variable-length MSB-first tokens from a `&[u64]` buffer of pre-filtered frames.
pub struct MemStreamProvider2<'a> {
    state: MemStreamState,
    data: &'a [u64],
    frame_size: usize,
}

impl<'a> MemStreamProvider2<'a> {
    /// Construct over `data`, with `frame_size` payload bits per frame (excluding status bits).
    #[must_use]
    pub fn new(data: &'a [u64], frame_size: usize) -> Self {
        debug_assert!(frame_size > 1 && frame_size <= 64);
        Self {
            state: MemStreamState { index: 0, bit: frame_size },
            data,
            frame_size,
        }
    }

    /// Override the current read position (mirrors C++ `set_position`).
    pub fn set_position(&mut self, state: MemStreamState) {
        debug_assert!(state.index <= self.data.len());
        debug_assert!(state.bit <= self.frame_size);
        self.state = state;
    }

    fn read(&self, state: &mut MemStreamState, n_bits: &mut i32, out: &mut u64) -> FetchResult {
        debug_assert!(*n_bits <= 64);
        *out = 0;
        while *n_bits > 0 {
            if state.bit == 0 {
                if state.index + 1 >= self.data.len() {
                    return FetchResult::EndOfData;
                }
                state.index += 1;
                state.bit = self.frame_size;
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

impl DecStreamProvider for MemStreamProvider2<'_> {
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

    fn skip(&mut self, n_bits: usize) -> bool {
        // Fast-forward the read cursor without extracting bits. Port of C++ `skip`.
        let mut n = n_bits;
        if n <= self.state.bit {
            self.state.bit -= n;
            return true;
        }
        n -= self.state.bit;
        let full_frames = n / self.frame_size;
        let remaining = n % self.frame_size;
        if self.state.index + 1 + full_frames >= self.data.len() {
            return false;
        }
        self.state.index += 1 + full_frames;
        self.state.bit = self.frame_size - remaining;
        true
    }

    fn peek(&mut self, n_bits: usize, out: &mut u64, pad: bool) -> bool {
        debug_assert!(n_bits <= 64);
        let mut n = n_bits as i32;
        let mut copy = self.state;
        let res = self.read(&mut copy, &mut n, out);
        if res != FetchResult::Okay {
            if pad {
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
        if bit_extract(self.data[self.state.index], self.state.bit, 0) != 0 {
            return Some(EventErrorCode::DataAfterEos);
        }
        for idx in (self.state.index + 1)..self.data.len() {
            if read_header(self.data[idx]) == 1 {
                break;
            }
            if bit_extract(self.data[idx], self.frame_size - 1, 0) != 0 {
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
