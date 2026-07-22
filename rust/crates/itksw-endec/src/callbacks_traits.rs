//! Callback traits. Rust port of the C++ concepts/interfaces in `endec/concepts/*` and
//! `endec/intf/*` (`EventCallback`, `OutputCallback`, `StreamCallback`) plus the
//! debug-token and stream-provider concepts from `DecStreamDefs.hpp`.

use crate::errors::{
    ErrorAction, ErrorContext, EventError, EventErrorCode, MemStreamContext, MemStreamState,
    OutputError,
};

/// Decode-side sink receiving decoded events and hits.
pub trait EventCallback {
    /// Start the first event of a stream with the given tag.
    fn evt_init(&mut self, tag: u8);
    /// Start a subsequent (internal) event with the given tag.
    fn evt_next(&mut self, tag: u8);
    /// Finish the current event.
    fn evt_done(&mut self);
    /// Add a decoded hit.
    fn add_hit(&mut self, col: u16, row: u16, tot: u16);
    /// Add a decoded quarter core by hitmap + packed ToTs.
    fn add_hmap(&mut self, qcol: u8, qrow: u8, hmap: u16, tots: u64);
    /// Add a decoded quarter core by packed QToT.
    fn add_qcore(&mut self, qcol: u8, qrow: u8, qtot: u64);
    /// Report a decode error, optionally with the stream context where it was detected;
    /// return whether to drop the rest of the event.
    fn on_error(&mut self, error: EventError, context: Option<ErrorContext<'_>>) -> ErrorAction;
}

/// Encode-side sink receiving 64-bit output frames.
pub trait OutputCallback {
    /// Mark the start of a stream.
    fn out_init(&mut self);
    /// Finalize the stream.
    fn out_done(&mut self);
    /// Emit one 64-bit data frame.
    fn out_data(&mut self, data: u64);
    /// Report an encoding error; return whether to drop the rest of the event.
    fn on_error(&mut self, error: OutputError) -> ErrorAction;
}

/// Bit-level encode sink between `EncStream` and `EncCore`.
pub trait StreamCallback {
    /// Mark the start of a bit stream.
    fn stream_init(&mut self);
    /// Mark the end of a bit stream.
    fn stream_done(&mut self);
    /// Emit `num` bits (LSB-aligned in `bits`).
    fn stream_bits(&mut self, bits: u64, num: u8);
    /// Report an encoding error; return whether to drop the rest of the event.
    fn on_error(&mut self, error: OutputError) -> ErrorAction;
}

/// The type of token seen by a [`DebugEventCallback`].
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum TokenType {
    /// First-event tag.
    Tag,
    /// Internal-event integer tag.
    IntTag,
    /// Quarter-core column.
    CCol,
    /// Quarter-core row.
    QRow,
    /// Quarter-core hitmap.
    Hitmap,
    /// Pixel ToT.
    ToT,
    /// The two status bits (is_last, is_neighbour).
    Ctrl,
}

/// Optional debug channel receiving every raw decoded token. Rust port of the
/// `concepts::DebugEventCallback` concept.
pub trait DebugEventCallback {
    /// Called at the start of decoding a data chunk, with its stream context.
    fn on_decode_begin(&mut self, _context: MemStreamContext<'_>) {}
    /// Called at the end of decoding a data chunk.
    fn on_decode_end(&mut self) {}
    /// Called for each decoded token, with the stream position after reading it.
    fn on_token(&mut self, token: u64, n_bits: usize, tt: TokenType, position: MemStreamState);
}

/// A no-op debug callback (zero-sized), matching the C++ `DebugEventVoid`.
#[derive(Debug, Clone, Copy, Default)]
pub struct DebugEventVoid;

impl DebugEventCallback for DebugEventVoid {
    #[inline]
    fn on_decode_begin(&mut self, _context: MemStreamContext<'_>) {}
    #[inline]
    fn on_decode_end(&mut self) {}
    #[inline]
    fn on_token(&mut self, _token: u64, _n_bits: usize, _tt: TokenType, _position: MemStreamState) {}
}

/// A bit source for the decoder. Rust port of the `DecStreamProvider` concept.
pub trait DecStreamProvider {
    /// Read `n_bits` bits without advancing; if `pad`, zero-extend when short and succeed.
    fn peek(&mut self, n_bits: usize, out: &mut u64, pad: bool) -> bool;
    /// Read `n_bits` bits, advancing on success.
    fn fetch(&mut self, n_bits: usize, out: &mut u64) -> bool;
    /// Advance past `n_bits` bits without materializing them, returning `false` if the stream
    /// ends first. Semantically `fetch` with the value discarded, but providers can skip the
    /// per-bit extraction. The default falls back to `fetch`.
    fn skip(&mut self, n_bits: usize) -> bool {
        let mut out = 0u64;
        self.fetch(n_bits, &mut out)
    }
    /// Signal EOS; returns an error code if trailing data remains.
    fn reached_eos(&mut self) -> Option<EventErrorCode>;
    /// Current read position in the stream.
    fn get_position(&self) -> MemStreamState;
    /// Data context of the stream.
    fn get_context(&self) -> MemStreamContext<'_>;
}
