//! Frame-packing encoder core. Rust port of `endec/EncCore.hpp`.
//!
//! Packs the variable-length token bit stream (from [`EncStream`]) into 64-bit ITkPix frames
//! with the ES/NS + chip-ID header, forwarding finished frames to an [`OutputCallback`].

use crate::callbacks_traits::{OutputCallback, StreamCallback};
use crate::enc_stream::EncStream;
use crate::errors::OutputError;
use crate::options::{EncoderOptions, Options};
use itksw_defs::{mask, ChipType};

/// Packs stream bits into 64-bit frames and forwards them to an output callback.
///
/// This is the [`StreamCallback`] that [`EncStream`] drives; it also carries the frame buffer
/// and stream-marker state. It owns the output callback (the C++ core holds a reference; here
/// ownership is handed in and can be taken back via [`EncCore::into_output`]).
struct FramePacker<O: OutputCallback> {
    opt: Options,
    enc_opt: EncoderOptions,
    reserved_bits: i32,
    cb: O,
    /// Current frame being built.
    buf: u64,
    /// Bits used in the current frame (starts at `reserved_bits`).
    buf_used: i32,
    /// Is the current frame the end of a stream (RD53C)?
    es: bool,
    /// Is the current frame the start of a stream (RD53B)?
    ns: bool,
}

impl<O: OutputCallback> FramePacker<O> {
    fn new(opt: Options, enc_opt: EncoderOptions, cb: O) -> Self {
        let reserved_bits = opt.reserved_bits();
        Self {
            opt,
            enc_opt,
            reserved_bits,
            cb,
            buf: 0,
            buf_used: reserved_bits,
            es: false,
            ns: false,
        }
    }

    fn clear_buffer(&mut self) {
        self.buf = 0;
        self.buf_used = self.reserved_bits;
    }

    fn bits_left(&self) -> i32 {
        64 - self.buf_used
    }

    fn flush_buffer(&mut self) {
        let mut header = 0u64;
        if self.enc_opt.chip_type == ChipType::Rd53b {
            header |= u64::from(self.ns) << 63;
        } else {
            header |= u64::from(self.es) << 63;
        }
        self.es = false;
        self.ns = false;
        if self.opt.en_chip_id {
            header |= u64::from(self.enc_opt.chip_id) << 61;
        }
        self.cb.out_data(header | self.buf);
        self.clear_buffer();
    }

    fn push_partial(&mut self, token: u64, bits: usize) {
        let shift = self.bits_left() - bits as i32;
        debug_assert!(shift >= 0);
        self.buf |= token << shift;
        debug_assert_eq!(self.buf >> (64 - self.reserved_bits), 0);
        self.buf_used += bits as i32;
        if self.bits_left() == 0 {
            self.flush_buffer();
        }
    }

    fn push_token(&mut self, mut token: u64, mut bits: usize) {
        while bits as i32 > self.bits_left() {
            let left = self.bits_left() as usize;
            let partial = (token & (mask(left) << (bits - left))) >> (bits - left);
            self.push_partial(partial, left);
            bits -= left;
            token &= mask(bits);
        }
        self.push_partial(token, bits);
    }
}

impl<O: OutputCallback> StreamCallback for FramePacker<O> {
    fn stream_init(&mut self) {
        self.ns = true;
    }
    fn stream_done(&mut self) {
        self.es = true;
    }
    fn stream_bits(&mut self, bits: u64, num: u8) {
        self.push_token(bits, usize::from(num));
    }
    fn on_error(&mut self, error: OutputError) -> crate::errors::ErrorAction {
        self.cb.on_error(error)
    }
}

/// Encodes ITkPix frames from hit data.
///
/// Call order: [`initialize`](Self::initialize), then per event
/// [`evt_init`](Self::evt_init)/[`evt_next`](Self::evt_next) →
/// `add_hit`/`add_hmap`/`add_qcore` → [`evt_done`](Self::evt_done), then
/// [`finalize`](Self::finalize). Hits must be given in ascending QRow order per QColumn.
pub struct EncCore<O: OutputCallback> {
    stream: EncStream,
    packer: FramePacker<O>,
}

impl<O: OutputCallback> EncCore<O> {
    /// Construct a new core writing frames to `cb` (ownership handed in).
    ///
    /// Panics (debug) on the unimplemented `en_l1id`/`en_bcid`/`en_crc` options, matching the
    /// C++ asserts.
    pub fn new(opt: Options, cb: O, enc_opt: EncoderOptions) -> Self {
        debug_assert!(!opt.en_l1id && !opt.en_bcid && !opt.en_crc);
        Self {
            stream: EncStream::new(opt),
            packer: FramePacker::new(opt, enc_opt, cb),
        }
    }

    /// Consume the core and return the owned output callback.
    pub fn into_output(self) -> O {
        self.packer.cb
    }

    /// Borrow the owned output callback.
    pub fn output(&self) -> &O {
        &self.packer.cb
    }

    /// Initialize the encoder.
    pub fn initialize(&mut self) {
        self.packer.es = false;
        self.packer.ns = false;
        self.packer.clear_buffer();
        self.packer.cb.out_init();
        self.stream.initialize(&mut self.packer);
    }

    /// Finalize the encoder, flushing all buffers (and a filler frame if needed).
    pub fn finalize(&mut self) {
        self.stream.finalize(&mut self.packer);
        let needs_filler = self.packer.bits_left() < 6 && self.packer.opt.en_eos;
        self.packer.flush_buffer();
        if needs_filler {
            self.packer.flush_buffer();
        }
        self.packer.cb.out_done();
    }

    /// Start an event with the given tag.
    pub fn evt_init(&mut self, tag: u8) {
        self.stream.evt_init(&mut self.packer, tag);
    }

    /// Start an internal event with the given tag.
    pub fn evt_next(&mut self, tag: u8) {
        self.stream.evt_next(&mut self.packer, tag);
    }

    /// End the current event.
    pub fn evt_done(&mut self) {
        self.stream.evt_done(&mut self.packer);
    }

    /// Add a hit.
    pub fn add_hit(&mut self, col: u16, row: u16, tot: u16) {
        self.stream.add_hit(&mut self.packer, col, row, tot);
    }

    /// Add a quarter core by hitmap + packed ToTs.
    pub fn add_hmap(&mut self, qcol: u8, qrow: u8, hmap: u16, tots: u64) {
        self.stream.add_hmap(&mut self.packer, qcol, qrow, hmap, tots);
    }

    /// Add a quarter core by packed QToT.
    pub fn add_qcore(&mut self, qcol: u8, qrow: u8, qtot: u64) {
        self.stream.add_qcore(&mut self.packer, qcol, qrow, qtot);
    }
}
