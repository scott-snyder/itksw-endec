//! Bit-stream encoder. Rust port of `endec/EncStream.hpp`.
//!
//! Produces the token bit stream from hits, using two-level quarter-core buffering to derive
//! the `is_last` / `is_neighbour` control bits (which depend on the *next* qcore).
//!
//! Unlike the C++ class (which stores a `StreamCallback&`), this holds only encoder state and
//! takes the callback as a `&mut impl StreamCallback` argument on each method. That avoids the
//! self-referential `EncCore`/`EncStream` cycle while preserving identical behaviour.

use crate::binary_tree;
use crate::callbacks_traits::StreamCallback;
use crate::errors::{ErrorAction, OutputError, OutputErrorCode};
use crate::options::Options;
use itksw_defs::{
    global_to_qcore, qcore_offset_to_index, N_CCOL, N_COL_IN_CCOL, N_QROW, N_ROW_IN_QROW, ZERO_TOT,
};
use itksw_ds::QCoreHit;

/// Encodes the ITkPix bit stream from hits, driving a [`StreamCallback`].
pub struct EncStream {
    opt: Options,
    /// Last processed QRow for each QCol (affects the `is_neighbour` bit).
    last_q_row: [i32; N_CCOL as usize],
    /// The QCol last emitted (affects the `is_last` bit).
    last_sent_qcol: i32,
    buffered_valid: bool,
    buffered_qcore: QCoreHit,
    current_qcore: QCoreHit,
    current_qcore_valid: bool,
}

impl EncStream {
    /// Construct a new stream encoder.
    #[must_use]
    pub fn new(opt: Options) -> Self {
        Self {
            opt,
            last_q_row: [-1; N_CCOL as usize],
            last_sent_qcol: -1,
            buffered_valid: false,
            buffered_qcore: QCoreHit::default(),
            current_qcore: QCoreHit::default(),
            current_qcore_valid: false,
        }
    }

    /// Initialize the encoder (emits `stream_init`).
    pub fn initialize<C: StreamCallback>(&mut self, cb: &mut C) {
        cb.stream_init();
        self.reset_state();
    }

    /// Finalize the encoder (emits `stream_done`).
    pub fn finalize<C: StreamCallback>(&mut self, cb: &mut C) {
        cb.stream_done();
    }

    /// Start the first event of the stream.
    pub fn evt_init<C: StreamCallback>(&mut self, cb: &mut C, tag: u8) {
        cb.stream_bits(u64::from(tag), 8);
    }

    /// Start an internal event.
    pub fn evt_next<C: StreamCallback>(&mut self, cb: &mut C, tag: u8) {
        cb.stream_bits(0x700 | u64::from(tag), 11);
    }

    /// End the current event, flushing both qcore buffer levels.
    pub fn evt_done<C: StreamCallback>(&mut self, cb: &mut C) {
        self.flush_current_qcore(cb);
        self.flush_buffered_qcore(cb, -1);
        self.reset_state();
    }

    /// Add a single hit.
    pub fn add_hit<C: StreamCallback>(&mut self, cb: &mut C, col: u16, row: u16, tot: u16) {
        self.add_hit_internal(cb, col, row, tot);
    }

    /// Add a quarter core from a hitmap + packed ToTs (only hitmap-flagged pixels count).
    pub fn add_hmap<C: StreamCallback>(&mut self, cb: &mut C, qcol: u8, qrow: u8, hmap: u16, tots: u64) {
        let mut tot_ptr = i32::from(hmap.count_ones() as u16);
        for index in (0..16).rev() {
            let (col_off, row_off) = itksw_defs::qcore_index_to_offset(index);
            if ((hmap >> index) & 1) == 1 {
                let tot = ((tots >> ((tot_ptr - 1) * 4)) & 0xf) as u16;
                tot_ptr -= 1;
                let (col, row) =
                    itksw_defs::qcore_to_global(i32::from(qcol), i32::from(qrow), col_off, row_off);
                self.add_hit_internal(cb, col as u16, row as u16, tot);
            }
        }
    }

    /// Add a quarter core from a packed QToT (valid where nibble != 0xf).
    pub fn add_qcore<C: StreamCallback>(&mut self, cb: &mut C, qcol: u8, qrow: u8, qtot: u64) {
        for index in (0..16).rev() {
            let (col_off, row_off) = itksw_defs::qcore_index_to_offset(index);
            let (col, row) =
                itksw_defs::qcore_to_global(i32::from(qcol), i32::from(qrow), col_off, row_off);
            let tot = itksw_defs::qtot_get_hit(qtot, col_off, row_off);
            self.add_hit_internal(cb, col as u16, row as u16, u16::from(tot));
        }
    }

    fn reset_state(&mut self) {
        self.last_q_row = [-1; N_CCOL as usize];
        self.last_sent_qcol = -1;
        self.buffered_valid = false;
        self.buffered_qcore = QCoreHit::default();
        self.current_qcore = QCoreHit::default();
        self.current_qcore_valid = false;
    }

    /// Report an error; returns true if the rest should be aborted.
    fn throw_error<C: StreamCallback>(&mut self, cb: &mut C, qcol: u8, qrow: u8, code: OutputErrorCode) -> bool {
        let err = OutputError { code, qcol, qrow };
        cb.on_error(err) == ErrorAction::DropEvent
    }

    fn add_hit_internal<C: StreamCallback>(&mut self, cb: &mut C, col: u16, row: u16, tot: u16) {
        let (qcol, qrow, _, _) = global_to_qcore(i32::from(col), i32::from(row));

        if (qcol < 0 || qcol >= N_CCOL)
            && self.throw_error(cb, qcol as u8, qrow as u8, OutputErrorCode::QcolRangeError)
        {
            return;
        }
        if (qrow < 0 || qrow >= N_QROW)
            && self.throw_error(cb, qcol as u8, qrow as u8, OutputErrorCode::QrowRangeError)
        {
            return;
        }
        if tot == u16::from(ZERO_TOT)
            && self.throw_error(cb, qcol as u8, qrow as u8, OutputErrorCode::TotNohitError)
        {
            return;
        }

        let hit = itksw_ds::Hit::new(col, row, tot);
        if self.current_qcore_valid {
            if i32::from(self.current_qcore.get_qcol()) == qcol
                && i32::from(self.current_qcore.get_qrow()) == qrow
            {
                self.current_qcore.set_hit_obj(hit);
            } else {
                self.flush_current_qcore(cb);
                self.current_qcore = QCoreHit::from_hit(hit);
                self.current_qcore_valid = true;
            }
        } else {
            self.current_qcore = QCoreHit::from_hit(hit);
            self.current_qcore_valid = true;
        }
    }

    fn flush_current_qcore<C: StreamCallback>(&mut self, cb: &mut C) {
        if !self.current_qcore_valid {
            return;
        }
        let qcol = i32::from(self.current_qcore.get_qcol());
        if !self.flush_buffered_qcore(cb, qcol) {
            return;
        }
        self.buffered_qcore = self.current_qcore;
        self.buffered_valid = true;
        self.current_qcore_valid = false;
    }

    /// Emit the buffered qcore. Returns whether it succeeded (false = aborted on error).
    fn flush_buffered_qcore<C: StreamCallback>(&mut self, cb: &mut C, new_qcol: i32) -> bool {
        if !self.buffered_valid {
            return true;
        }

        let buffered_qcol = i32::from(self.buffered_qcore.get_qcol());
        let buffered_qrow = i32::from(self.buffered_qcore.get_qrow());
        let is_last = new_qcol != buffered_qcol;
        let mut is_neighbour = false;
        let last_qrow = self.last_q_row[buffered_qcol as usize];
        if last_qrow >= 0 && last_qrow == buffered_qrow - 1 {
            is_neighbour = true;
        } else if last_qrow > buffered_qrow
            && self.throw_error(cb, buffered_qcol as u8, buffered_qrow as u8, OutputErrorCode::QrowOrderError)
        {
            return false;
        }

        if self.last_sent_qcol != buffered_qcol {
            cb.stream_bits((buffered_qcol + 1) as u64, 6);
        }
        cb.stream_bits(u64::from(is_last), 1);
        cb.stream_bits(u64::from(is_neighbour), 1);
        if !is_neighbour {
            cb.stream_bits(u64::from(self.buffered_qcore.get_qrow()), 8);
        }

        // Build the hitmap and gather ToTs in the qcore's pixel order.
        let mut hits = 0usize;
        let mut lut_index = 0u16;
        let mut tots = [0u8; 16];
        for pix_row in 0..N_ROW_IN_QROW {
            for pix_col in 0..N_COL_IN_CCOL {
                let tot = self.buffered_qcore.get_tot(pix_col as u16, pix_row as u16);
                if self.buffered_qcore.has_hit(pix_col as u16, pix_row as u16) {
                    lut_index |= 1 << qcore_offset_to_index(pix_col, pix_row);
                    tots[hits] = tot;
                    hits += 1;
                }
            }
        }

        if !self.opt.raw_hitmap {
            let mut encoded = 0u32;
            let len = binary_tree::encode(u32::from(lut_index), &mut encoded);
            cb.stream_bits(u64::from(encoded >> (30 - len)), len as u8);
        } else {
            cb.stream_bits(u64::from(lut_index), 16);
        }
        if !self.opt.drop_tot {
            for &t in tots.iter().take(hits) {
                cb.stream_bits(u64::from(t), 4);
            }
        }

        self.last_sent_qcol = buffered_qcol;
        self.last_q_row[buffered_qcol as usize] = buffered_qrow;
        self.buffered_valid = false;
        true
    }
}
