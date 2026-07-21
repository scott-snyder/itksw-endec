//! Frame-by-frame RD53B decoder. Rust port of `endec/DecoderV1.hpp`.
//!
//! `DecoderV1` accepts raw FELIX bytes (optionally chip-ID filtered / reordered), groups them
//! into events in a [`DecodeBuffer`], and decodes each event. Unlike [`DecoderV2`], the last
//! incomplete event is decoded *incrementally* as more frames arrive, resuming the
//! [`decode_stream`] state machine from a saved position.
//!
//! [`DecoderV2`]: crate::dec_v2::DecoderV2

use crate::callbacks_traits::{DebugEventCallback, DebugEventVoid, DecStreamProvider, EventCallback};
use crate::dec_stream::{decode_stream, decode_stream_end, DecState, DecStreamState};
use crate::decode_buffer::{
    copy_single_fe_v1, data_format, decode_full_event, ChipIDBehaviour, DecodeBuffer,
};
use crate::errors::MemStreamState;
use crate::mem_stream2::MemStreamProvider2;
use crate::options::Options;
use itksw_defs::ChipType;

/// RD53B decoder that resumes across frame-by-frame input. Rust port of `DecoderV1`.
pub struct DecoderV1<C: EventCallback, D: DebugEventCallback = DebugEventVoid> {
    opt: Options,
    cb: C,
    debug_cb: D,
    cid_behaviour: ChipIDBehaviour,
    chip_id: u8,
    buffer: DecodeBuffer,
    stream_state: DecStreamState,
    stream_position: MemStreamState,
    incomplete_decoded: bool,
}

impl<C: EventCallback> DecoderV1<C, DebugEventVoid> {
    /// Construct without a debug callback.
    pub fn new(opt: Options, cb: C, cid_behaviour: ChipIDBehaviour, chip_id: u8) -> Self {
        Self::with_debug(opt, cb, cid_behaviour, chip_id, DebugEventVoid)
    }
}

impl<C: EventCallback, D: DebugEventCallback> DecoderV1<C, D> {
    /// Construct with an explicit debug callback.
    pub fn with_debug(
        opt: Options,
        cb: C,
        cid_behaviour: ChipIDBehaviour,
        chip_id: u8,
        debug_cb: D,
    ) -> Self {
        let mut buffer = DecodeBuffer::new();
        buffer.reserve_events(16);
        let frame_size = (64 - opt.reserved_bits()) as usize;
        Self {
            opt,
            cb,
            debug_cb,
            cid_behaviour,
            chip_id,
            buffer,
            stream_state: DecStreamState::default(),
            stream_position: MemStreamState { index: 0, bit: frame_size },
            incomplete_decoded: false,
        }
    }

    fn frame_size(&self) -> usize {
        (64 - self.opt.reserved_bits()) as usize
    }

    /// Reset all state before decoding.
    pub fn initialize(&mut self) {
        self.buffer.clear();
        self.stream_state.reset();
        self.stream_position = MemStreamState { index: 0, bit: self.frame_size() };
        self.incomplete_decoded = false;
    }

    /// Ingest a chunk of FELIX bytes (natural order).
    pub fn decode(&mut self, data: &[u8]) {
        let behaviour = if self.opt.en_chip_id {
            self.cid_behaviour
        } else {
            ChipIDBehaviour::Ignore
        };
        copy_single_fe_v1(&mut self.buffer, data, &mut self.cb, behaviour, self.chip_id, false);
        self.decode_buffer(false);
    }

    /// Ingest a chunk of FELIX bytes with the 32-bit-half reordering undone.
    pub fn decode_reorder(&mut self, data: &[u8]) {
        let behaviour = if self.opt.en_chip_id {
            self.cid_behaviour
        } else {
            ChipIDBehaviour::Ignore
        };
        copy_single_fe_v1(&mut self.buffer, data, &mut self.cb, behaviour, self.chip_id, true);
        self.decode_buffer(false);
    }

    /// Flush any buffered incomplete event.
    pub fn finalize(&mut self) {
        self.decode_buffer(true);
    }

    /// Borrow the owned callback.
    pub fn callback(&self) -> &C {
        &self.cb
    }
    /// Mutably borrow the owned callback.
    pub fn callback_mut(&mut self) -> &mut C {
        &mut self.cb
    }
    /// Consume the decoder and return the owned callback.
    pub fn into_callback(self) -> C {
        self.cb
    }

    fn decode_buffer(&mut self, force_last: bool) {
        let fmt = data_format(ChipType::Rd53b, self.opt);

        while !self.buffer.buffered_events.is_empty() {
            let last_event_is_incomplete =
                !self.buffer.complete && self.buffer.buffered_events.len() == 1;
            if last_event_is_incomplete {
                break;
            }

            if !self.incomplete_decoded {
                let front = std::mem::take(&mut self.buffer.buffered_events[0]);
                decode_full_event(&front, fmt, &mut self.cb, &mut self.debug_cb);
            }
            self.buffer.buffered_events.remove(0);
            self.stream_state.reset();
            self.stream_position = MemStreamState { index: 0, bit: self.frame_size() };
            self.incomplete_decoded = false;
        }

        if self.buffer.buffered_events.is_empty() || self.buffer.complete || self.incomplete_decoded {
            return;
        }

        // Exactly one incomplete event remains: decode it incrementally, resuming from the
        // saved position.
        let frame_size = self.frame_size();
        let incomplete_event = self.buffer.buffered_events.last().unwrap();
        let mut prov = MemStreamProvider2::new(incomplete_event, frame_size);
        prov.set_position(self.stream_position);
        self.debug_cb.on_decode_begin(prov.get_context());

        if self.stream_position.index >= incomplete_event.len() {
            if force_last && self.stream_state.started_evt {
                decode_stream_end(&fmt, &mut self.cb, &mut prov, &mut self.debug_cb, &mut self.stream_state);
                self.incomplete_decoded = true;
            }
            self.debug_cb.on_decode_end();
            return;
        }

        decode_stream(&fmt, &mut self.cb, &mut prov, &mut self.debug_cb, &mut self.stream_state);
        self.stream_position = prov.get_position();

        if self.stream_state.state == DecState::Done {
            self.incomplete_decoded = true;
            self.debug_cb.on_decode_end();
            return;
        }

        if force_last && self.stream_state.started_evt {
            decode_stream_end(&fmt, &mut self.cb, &mut prov, &mut self.debug_cb, &mut self.stream_state);
            self.incomplete_decoded = true;
        }
        self.debug_cb.on_decode_end();
    }
}
