//! Frame decoder. Rust port of `endec/DecCore.hpp`.
//!
//! Buffers incomplete streams across `decode` calls, finds stream ends, and drives the
//! [`decode_stream`] state machine per complete stream.

use crate::callbacks_traits::{DebugEventCallback, DebugEventVoid, DecStreamProvider, EventCallback};
use crate::dec_stream::{decode_stream, decode_stream_end, DecStreamState};
use crate::errors::{ErrorAction, EventError, EventErrorCode};
use crate::mem_stream::MemStreamProvider;
use crate::options::{DataFormat, Options};
use itksw_defs::{bit_extract, find_eos_rd53b, find_eos_rd53c, read_header, ChipType};

/// Object-safe decoder interface for the boxed/runtime path (mirrors the C++ `intf::DecCore`
/// returned by `make_decoder`).
pub trait DecCoreIntf {
    /// Initialize before decoding.
    fn initialize(&mut self);
    /// Finalize after all data (processes buffered frames).
    fn finalize(&mut self);
    /// Decode a single 64-bit frame.
    fn decode_word(&mut self, data: u64);
    /// Decode a slice of 64-bit frames.
    fn decode_frames(&mut self, frames: &[u64]);
    /// Decode a byte slice in FELIX output order.
    fn decode_bytes(&mut self, bytes: &[u8]);
    /// Set the chip-ID filter mask.
    fn set_chip_id_filter(&mut self, filter: u8);
}

/// The decode engine: format, chip-ID filter, and the cross-call frame buffer, without an
/// owned callback. The callback is supplied per call as `&mut impl EventCallback` / debug
/// callback, which lets the Python bindings drive decoding against a callback object that
/// lives in a separate Python handle (matching the C++ `make_decoder` sharing model).
pub struct DecEngine {
    fmt: DataFormat,
    chip_id_filter: u8,
    buffer: Vec<u64>,
}

impl DecEngine {
    /// Construct for a data format.
    #[must_use]
    pub fn new(fmt: DataFormat) -> Self {
        debug_assert!(
            !fmt.options.en_l1id
                && !fmt.options.en_bcid
                && !fmt.options.en_crc
                && !fmt.options.raw_hitmap
        );
        Self {
            fmt,
            chip_id_filter: 0b1111,
            buffer: Vec::new(),
        }
    }

    /// Set the chip-ID filter mask.
    pub fn set_chip_id_filter(&mut self, filter: u8) {
        debug_assert!(self.fmt.options.en_chip_id);
        self.chip_id_filter = filter;
    }

    /// Initialize before decoding.
    pub fn initialize(&mut self) {
        self.buffer.clear();
    }

    fn find_eos(&self, buffer: &[u64], start_index: usize) -> Option<usize> {
        match self.fmt.chip_type {
            ChipType::Rd53b => find_eos_rd53b(buffer, start_index, self.chip_id_filter),
            ChipType::Rd53c => find_eos_rd53c(buffer, start_index, self.chip_id_filter),
        }
    }

    fn decode_one_stream<C: EventCallback, D: DebugEventCallback>(
        &self,
        cb: &mut C,
        debug_cb: &mut D,
        frames: &[u64],
    ) {
        let reserved = self.fmt.options.reserved_bits();
        let mut prov = MemStreamProvider::new(frames, (64 - reserved) as usize, self.chip_id_filter);
        let mut state = DecStreamState::default();
        debug_cb.on_decode_begin(prov.get_context());
        decode_stream(&self.fmt, cb, &mut prov, debug_cb, &mut state);
        decode_stream_end(&self.fmt, cb, &mut prov, debug_cb, &mut state);
        debug_cb.on_decode_end();
    }

    fn decode_buffer<C: EventCallback, D: DebugEventCallback>(&mut self, cb: &mut C, debug_cb: &mut D) {
        let buffered = std::mem::take(&mut self.buffer);
        self.decode_one_stream(cb, debug_cb, &buffered);
        self.buffer = buffered;
        self.buffer.clear();
    }

    /// Finalize after all data, flushing any buffered incomplete stream.
    pub fn finalize<C: EventCallback, D: DebugEventCallback>(&mut self, cb: &mut C, debug_cb: &mut D) {
        if self.buffer.is_empty() {
            return;
        }
        if self.fmt.chip_type == ChipType::Rd53c {
            let last_frame = *self.buffer.last().unwrap();
            if read_header(last_frame) != 1 {
                let error = EventError {
                    code: EventErrorCode::DroppedFrames,
                    qcol: 0,
                    qrow: 0,
                };
                if cb.on_error(error, None) == ErrorAction::DropEvent {
                    return;
                }
            }
        }
        self.decode_buffer(cb, debug_cb);
    }

    /// Decode a slice of 64-bit frames.
    pub fn decode_frames<C: EventCallback, D: DebugEventCallback>(
        &mut self,
        cb: &mut C,
        debug_cb: &mut D,
        frames: &[u64],
    ) {
        let data_size = frames.len();
        let mut cur_idx = 0usize;

        if !self.buffer.is_empty() {
            if self.fmt.chip_type == ChipType::Rd53b
                && data_size > 0
                && bit_extract(frames[0], 63, 63) == 1
            {
                self.decode_buffer(cb, debug_cb);
            }

            let buffered_end = self.find_eos(frames, cur_idx);
            let had_value = buffered_end.is_some();
            let end_idx = buffered_end.unwrap_or(data_size - 1);
            self.buffer.extend_from_slice(&frames[cur_idx..=end_idx]);
            if had_value {
                self.decode_buffer(cb, debug_cb);
            }
            cur_idx = end_idx + 1;
        }

        while cur_idx < data_size {
            if frames[cur_idx] == 0
                && self.fmt.chip_type == ChipType::Rd53c
                && self.fmt.options.en_eos
            {
                cur_idx += 1;
            } else {
                match self.find_eos(frames, cur_idx) {
                    None => break,
                    Some(stream_end) => {
                        self.decode_one_stream(cb, debug_cb, &frames[cur_idx..=stream_end]);
                        cur_idx = stream_end + 1;
                    }
                }
            }
        }

        if cur_idx < data_size {
            self.buffer.extend_from_slice(&frames[cur_idx..data_size]);
        }
    }

    /// Decode a single 64-bit frame.
    pub fn decode_word<C: EventCallback, D: DebugEventCallback>(
        &mut self,
        cb: &mut C,
        debug_cb: &mut D,
        data: u64,
    ) {
        self.decode_frames(cb, debug_cb, &[data]);
    }

    /// Decode a byte slice in FELIX output order (swaps the two 32-bit halves per word).
    pub fn decode_bytes<C: EventCallback, D: DebugEventCallback>(
        &mut self,
        cb: &mut C,
        debug_cb: &mut D,
        bytes: &[u8],
    ) {
        if bytes.len() % 8 != 0 {
            cb.on_error(
                EventError {
                    code: EventErrorCode::TruncatedStream,
                    qcol: 0,
                    qrow: 0,
                },
                None,
            );
        }
        let n = bytes.len() / 8;
        let mut frames = Vec::with_capacity(n);
        for i in 0..n {
            let mut word = [0u8; 8];
            word.copy_from_slice(&bytes[i * 8..i * 8 + 8]);
            let f = u64::from_le_bytes(word);
            frames.push((f >> 32) | (f << 32));
        }
        self.decode_frames(cb, debug_cb, &frames);
    }
}

/// Decodes ITkPix frames into events, delivering results to an owned [`EventCallback`].
///
/// Call order: [`initialize`](Self::initialize) → repeated `decode_*` → [`finalize`](Self::finalize).
pub struct DecCore<C: EventCallback, D: DebugEventCallback = DebugEventVoid> {
    engine: DecEngine,
    cb: C,
    debug_cb: D,
}

impl<C: EventCallback> DecCore<C, DebugEventVoid> {
    /// Construct with options + chip type, owning the callback (no debug callback).
    pub fn new(opt: Options, cb: C, chip_type: ChipType) -> Self {
        Self::with_debug(
            DataFormat { chip_type, options: opt },
            cb,
            DebugEventVoid,
        )
    }

    /// Construct from a [`DataFormat`], owning the callback (no debug callback).
    pub fn from_format(fmt: DataFormat, cb: C) -> Self {
        Self::with_debug(fmt, cb, DebugEventVoid)
    }
}

impl<C: EventCallback, D: DebugEventCallback> DecCore<C, D> {
    /// Construct with an explicit debug callback.
    pub fn with_debug(fmt: DataFormat, cb: C, debug_cb: D) -> Self {
        Self {
            engine: DecEngine::new(fmt),
            cb,
            debug_cb,
        }
    }

    /// Borrow the owned callback.
    pub fn callback(&self) -> &C {
        &self.cb
    }

    /// Mutably borrow the owned callback.
    pub fn callback_mut(&mut self) -> &mut C {
        &mut self.cb
    }

    /// Consume the core and return the owned callback.
    pub fn into_callback(self) -> C {
        self.cb
    }
}

impl<C: EventCallback, D: DebugEventCallback> DecCoreIntf for DecCore<C, D> {
    fn initialize(&mut self) {
        self.engine.initialize();
    }

    fn finalize(&mut self) {
        self.engine.finalize(&mut self.cb, &mut self.debug_cb);
    }

    fn decode_word(&mut self, data: u64) {
        self.engine.decode_word(&mut self.cb, &mut self.debug_cb, data);
    }

    fn decode_frames(&mut self, frames: &[u64]) {
        self.engine.decode_frames(&mut self.cb, &mut self.debug_cb, frames);
    }

    fn decode_bytes(&mut self, bytes: &[u8]) {
        self.engine.decode_bytes(&mut self.cb, &mut self.debug_cb, bytes);
    }

    fn set_chip_id_filter(&mut self, filter: u8) {
        self.engine.set_chip_id_filter(filter);
    }
}
