//! High-level encoder. Rust port of `endec/Encoder.hpp`.

use crate::callbacks_traits::OutputCallback;
use crate::enc_core::EncCore;
use crate::errors::{ErrorAction, OutputError};
use crate::options::{EncoderOptions, Options};
use itksw_defs::{iterate_by_q_core, ZERO_TOT};
use itksw_ds::{Hit, HitContainer, HitMap, HitVec};

/// A sink collecting encoded frames and errors. The C++ `Encoder` *is* its own
/// `OutputCallback`; here that role is a small owned struct held by the core.
#[derive(Debug, Default)]
struct VecSink {
    data: Vec<u64>,
    errors: Vec<OutputError>,
}

impl OutputCallback for VecSink {
    fn out_init(&mut self) {}
    fn out_done(&mut self) {}
    fn out_data(&mut self, data: u64) {
        self.data.push(data);
    }
    fn on_error(&mut self, error: OutputError) -> ErrorAction {
        self.errors.push(error);
        ErrorAction::Continue
    }
}

/// Encodes full hit maps / vectors into 64-bit ITkPix frames.
///
/// Mirrors the C++ `Encoder`: `encode` drives one full event (`evt_init` → hits → `evt_done`)
/// bracketed by `initialize`/`finalize`, appending to the accumulated output.
pub struct Encoder {
    opt: Options,
    enc_opt: EncoderOptions,
    core: EncCore<VecSink>,
}

impl Encoder {
    /// Construct a new encoder.
    #[must_use]
    pub fn new(opt: Options, enc_opt: EncoderOptions) -> Self {
        Self {
            opt,
            enc_opt,
            core: EncCore::new(opt, VecSink::default(), enc_opt),
        }
    }

    /// Initialize the encoder for a fresh stream.
    pub fn initialize(&mut self) {
        self.core.initialize();
    }

    /// Finalize the current stream (flushing buffers and a filler frame if needed).
    pub fn finalize(&mut self) {
        self.core.finalize();
    }

    /// Encode a dense [`HitMap`] as one event with the given tag.
    ///
    /// This drives a full `evt_init` → hits → `evt_done` sequence, matching the C++
    /// `Encoder::encode`. Wrap calls in [`initialize`](Self::initialize) /
    /// [`finalize`](Self::finalize) to bracket a stream.
    pub fn encode_hitmap(&mut self, tag: u8, hmap: &HitMap) {
        self.core.evt_init(tag);
        // Collect first to avoid borrowing `self.core` in the closure while calling it.
        let mut hits: Vec<(u16, u16, u16)> = Vec::new();
        iterate_by_q_core(|col, row| {
            let tot = hmap.at(col as u16, row as u16);
            if tot != u16::from(ZERO_TOT) {
                hits.push((col as u16, row as u16, tot));
            }
        });
        for (col, row, tot) in hits {
            self.core.add_hit(col, row, tot);
        }
        self.core.evt_done();
    }

    /// Encode a [`HitVec`] as one event with the given tag.
    pub fn encode_hitvec(&mut self, tag: u8, hvec: &HitVec) {
        self.encode_hits(tag, &hvec.hits);
    }

    /// Encode a slice of [`Hit`]s as one event.
    ///
    /// The hits may be given in any order; they are sorted into ITkPix quarter-core order
    /// (ascending [`Hit::get_qcore_index`], i.e. `qcol*N_Q_ROW + qrow`) before encoding, matching
    /// the C++ `Encoder::encode(tag, vector<Hit>)` overload. A row-only sort would interleave
    /// quarter-cores and can trip `QROW_ORDER_ERROR` for multi-column events.
    pub fn encode_hits(&mut self, tag: u8, hits: &[Hit]) {
        let mut sorted = hits.to_vec();
        sorted.sort_by_key(Hit::get_qcore_index);
        self.core.evt_init(tag);
        for h in &sorted {
            self.core.add_hit(h.get_col(), h.get_row(), h.get_tot());
        }
        self.core.evt_done();
    }

    /// Encode any [`HitContainer`] as one event (hits sorted by row).
    pub fn encode_container<T: HitContainer>(&mut self, tag: u8, hits: &T) {
        let mut collected: Vec<Hit> = Vec::new();
        hits.iterate_hits(&mut |h| collected.push(h));
        self.encode_hits(tag, &collected);
    }

    /// The encoded 64-bit words accumulated so far.
    #[must_use]
    pub fn get_data(&self) -> &[u64] {
        &self.core.output().data
    }

    /// The accumulated encoding errors.
    #[must_use]
    pub fn get_errors(&self) -> &[OutputError] {
        &self.core.output().errors
    }

    /// Clear collected data and errors, resetting the core for reuse.
    pub fn clear(&mut self) {
        self.core = EncCore::new(self.opt, VecSink::default(), self.enc_opt);
    }
}
