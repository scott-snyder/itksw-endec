//! Frame-by-frame RD53C decoder. Rust port of `endec/DecoderV2.hpp`.
//!
//! `DecoderV2` buffers frames into ES-delimited events and decodes every *complete* event on
//! each call, retaining a trailing incomplete event for the next chunk. RD53C does not use the
//! EoS marker, so `en_eos` is rejected at construction with an `INVALID_SETTINGS` error.

use crate::callbacks_traits::{DebugEventCallback, DebugEventVoid, EventCallback};
use crate::decode_buffer::{
    copy_single_fe_v2, data_format, decode_full_event, ChipIDBehaviour, DecodeBuffer,
};
use crate::errors::{EventError, EventErrorCode};
use crate::options::Options;
use itksw_defs::ChipType;

/// RD53C decoder over frame-by-frame input. Rust port of `DecoderV2`.
pub struct DecoderV2<C: EventCallback, D: DebugEventCallback = DebugEventVoid> {
    opt: Options,
    cb: C,
    debug_cb: D,
    cid_behaviour: ChipIDBehaviour,
    chip_id: u8,
    buffer: DecodeBuffer,
}

impl<C: EventCallback> DecoderV2<C, DebugEventVoid> {
    /// Construct without a debug callback.
    pub fn new(opt: Options, cb: C, cid_behaviour: ChipIDBehaviour, chip_id: u8) -> Self {
        Self::with_debug(opt, cb, cid_behaviour, chip_id, DebugEventVoid)
    }
}

impl<C: EventCallback, D: DebugEventCallback> DecoderV2<C, D> {
    /// Construct with an explicit debug callback. If `opt.en_eos` is set it is cleared and an
    /// `INVALID_SETTINGS` error is reported, matching the C++ constructor.
    pub fn with_debug(
        opt: Options,
        mut cb: C,
        cid_behaviour: ChipIDBehaviour,
        chip_id: u8,
        debug_cb: D,
    ) -> Self {
        let mut opt = opt;
        if opt.en_eos {
            let _ = cb.on_error(
                EventError {
                    code: EventErrorCode::InvalidSettings,
                    qcol: 0,
                    qrow: 0,
                },
                None,
            );
            opt.en_eos = false;
        }
        let mut buffer = DecodeBuffer::new();
        buffer.reserve_events(16);
        Self {
            opt,
            cb,
            debug_cb,
            cid_behaviour,
            chip_id,
            buffer,
        }
    }

    /// Reset all state before decoding.
    pub fn initialize(&mut self) {
        self.buffer.clear();
    }

    /// Ingest a chunk of FELIX bytes (natural order).
    pub fn decode(&mut self, data: &[u8]) {
        let behaviour = if self.opt.en_chip_id {
            self.cid_behaviour
        } else {
            ChipIDBehaviour::Ignore
        };
        copy_single_fe_v2(&mut self.buffer, data, &mut self.cb, behaviour, self.chip_id, false);
        self.decode_buffer();
    }

    /// Ingest a chunk of FELIX bytes with the 32-bit-half reordering undone.
    pub fn decode_reorder(&mut self, data: &[u8]) {
        let behaviour = if self.opt.en_chip_id {
            self.cid_behaviour
        } else {
            ChipIDBehaviour::Ignore
        };
        copy_single_fe_v2(&mut self.buffer, data, &mut self.cb, behaviour, self.chip_id, true);
        self.decode_buffer();
    }

    /// Flush buffered complete events.
    pub fn finalize(&mut self) {
        self.decode_buffer();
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

    fn decode_buffer(&mut self) {
        let fmt = data_format(ChipType::Rd53c, self.opt);

        let mut num_complete_events = self.buffer.buffered_events.len();
        if !self.buffer.complete && num_complete_events > 0 {
            num_complete_events -= 1;
        }

        for idx in 0..num_complete_events {
            let event = std::mem::take(&mut self.buffer.buffered_events[idx]);
            decode_full_event(&event, fmt, &mut self.cb, &mut self.debug_cb);
        }

        if num_complete_events == self.buffer.buffered_events.len() {
            self.buffer.buffered_events.clear();
            self.buffer.complete = true;
        } else if num_complete_events > 0 {
            let incomplete_event = self.buffer.buffered_events.pop().unwrap();
            self.buffer.buffered_events.clear();
            self.buffer.buffered_events.push(incomplete_event);
        }
    }
}
