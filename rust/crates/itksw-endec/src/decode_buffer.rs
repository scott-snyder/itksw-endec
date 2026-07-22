//! Event buffering and frame-copy machinery. Rust port of `endec/DecodeBuffer.hpp`.
//!
//! The `DecoderV1`/`DecoderV2` frontends receive raw FELIX bytes frame-by-frame. This module
//! groups those frames into complete events (a [`DecodeBuffer`]), optionally filtering or
//! reordering by chip ID, and feeds each finished event to the [`decode_stream`] state machine
//! via [`decode_full_event`].
//!
//! The C++ code expresses the chip-ID/reorder matrix with template closures; here it is a
//! `match` on [`ChipIDBehaviour`] + a `reorder` flag inside the two generic copy routines,
//! which avoids borrow conflicts with the error callback.

use crate::callbacks_traits::{DebugEventCallback, DecStreamProvider, EventCallback};
use crate::dec_stream::{decode_stream, decode_stream_end, DecStreamState};
use crate::errors::{EventError, EventErrorCode};
use crate::mem_stream2::MemStreamProvider2;
use crate::options::{DataFormat, Options};
use itksw_defs::{bit_check, bit_extract, ChipType};

/// Whether/how a decoder checks the chip ID of incoming frames. Rust port of
/// `endec::ChipIDBehaviour`.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ChipIDBehaviour {
    /// Do not check chip ID at all.
    Ignore,
    /// Report an error on mismatching chip IDs.
    Check,
    /// Skip frames with mismatching chip IDs.
    Filter,
}

/// Buffered, not-yet-decoded events. Rust port of `endec::DecodeBuffer`.
#[derive(Debug, Default)]
pub struct DecodeBuffer {
    /// Each entry is the frames of one (possibly still incomplete) event.
    pub buffered_events: Vec<Vec<u64>>,
    /// Whether the last buffered event's data is complete.
    pub complete: bool,
}

impl DecodeBuffer {
    /// Construct an empty, complete buffer.
    #[must_use]
    pub fn new() -> Self {
        Self {
            buffered_events: Vec::new(),
            complete: true,
        }
    }

    /// Clear all buffered events and mark the buffer complete.
    pub fn clear(&mut self) {
        self.buffered_events.clear();
        self.complete = true;
    }

    /// Reserve space for `events` buffered events.
    pub fn reserve_events(&mut self, events: usize) {
        self.buffered_events.reserve(events);
    }
}

// === frame-level checks (DecodeBuffer namespace, distinct from defs::check_chip_id) ===

#[inline]
fn check_chip_id(frame: u64, chip_id: u8) -> bool {
    bit_extract(frame, 62, 61) == u64::from(chip_id)
}

#[inline]
fn check_es(frame: u64) -> bool {
    bit_check(frame, 63)
}

#[inline]
fn check_ns(frame: u64) -> bool {
    bit_check(frame, 63)
}

#[inline]
fn check_chip_id_reorder(frame: u64, chip_id: u8) -> bool {
    bit_extract(frame, 30, 29) == u64::from(chip_id)
}

#[inline]
fn check_es_reorder(frame: u64) -> bool {
    bit_check(frame, 31)
}

#[inline]
fn check_ns_reorder(frame: u64) -> bool {
    bit_check(frame, 31)
}

fn report_error<C: EventCallback>(err_cb: &mut C, code: EventErrorCode) {
    let _ = err_cb.on_error(EventError { code, qcol: 0, qrow: 0 }, None);
}

/// Interpret `data` as little-endian 64-bit frames, reporting a non-64-bit-round packet error
/// (and truncating) when the length is not a multiple of 8.
fn bytes_to_frames<C: EventCallback>(data: &[u8], err_cb: &mut C) -> Vec<u64> {
    let n_frames = data.len() / 8;
    if n_frames * 8 != data.len() {
        report_error(err_cb, EventErrorCode::Non64BitRoundPacket);
    }
    (0..n_frames)
        .map(|i| {
            let mut word = [0u8; 8];
            word.copy_from_slice(&data[i * 8..i * 8 + 8]);
            u64::from_le_bytes(word)
        })
        .collect()
}

// === ES search (returns index of frame *after* the last frame of the current event) ===

fn find_es<C: EventCallback>(
    frames: &[u64],
    behaviour: ChipIDBehaviour,
    chip_id: u8,
    reorder: bool,
    err_cb: &mut C,
) -> usize {
    match (behaviour, reorder) {
        (ChipIDBehaviour::Ignore, false) => {
            for (i, &frame) in frames.iter().enumerate() {
                if check_es(frame) {
                    return i + 1;
                }
            }
            frames.len()
        }
        (ChipIDBehaviour::Ignore, true) => {
            for (i, &frame) in frames.iter().enumerate() {
                if check_es_reorder(frame) {
                    return i + 1;
                }
            }
            frames.len()
        }
        (ChipIDBehaviour::Check, false) => {
            let mut had_id_error = false;
            for (i, &frame) in frames.iter().enumerate() {
                let header = frame >> 61;
                if !had_id_error && (header & 0b11) != u64::from(chip_id) {
                    report_error(err_cb, EventErrorCode::InvalidChipId);
                    had_id_error = true;
                }
                if header > 0b11 {
                    return i + 1;
                }
            }
            frames.len()
        }
        (ChipIDBehaviour::Check, true) => {
            let mut had_id_error = false;
            for (i, &frame) in frames.iter().enumerate() {
                let header = (frame >> (61 - 32)) & 0b111;
                if !had_id_error && (header & 0b11) != u64::from(chip_id) {
                    report_error(err_cb, EventErrorCode::InvalidChipId);
                    had_id_error = true;
                }
                if header > 0b11 {
                    return i + 1;
                }
            }
            frames.len()
        }
        (ChipIDBehaviour::Filter, false) => {
            let exp_header = 0b100u64 | u64::from(chip_id);
            for (i, &frame) in frames.iter().enumerate() {
                if (frame >> 61) == exp_header {
                    return i + 1;
                }
            }
            frames.len()
        }
        (ChipIDBehaviour::Filter, true) => {
            let exp_header = 0b100u64 | u64::from(chip_id);
            for (i, &frame) in frames.iter().enumerate() {
                if ((frame >> (61 - 32)) & 0b111) == exp_header {
                    return i + 1;
                }
            }
            frames.len()
        }
    }
}

// === copy of one event's frames into a destination buffer ===

fn copy_event(
    buff: &mut Vec<u64>,
    event: &[u64],
    behaviour: ChipIDBehaviour,
    chip_id: u8,
    reorder: bool,
) {
    match (behaviour, reorder) {
        // ignore / check: plain copy (no filtering)
        (ChipIDBehaviour::Ignore | ChipIDBehaviour::Check, false) => buff.extend_from_slice(event),
        (ChipIDBehaviour::Ignore | ChipIDBehaviour::Check, true) => {
            for &frame in event {
                buff.push(frame.rotate_left(32));
            }
        }
        (ChipIDBehaviour::Filter, false) => {
            for &frame in event {
                if check_chip_id(frame, chip_id) {
                    buff.push(frame);
                }
            }
        }
        (ChipIDBehaviour::Filter, true) => {
            for &frame in event {
                if check_chip_id_reorder(frame, chip_id) {
                    buff.push(frame.rotate_left(32));
                }
            }
        }
    }
}

fn event_is_complete_v2(frame: u64, behaviour: ChipIDBehaviour, chip_id: u8, reorder: bool) -> bool {
    match (behaviour, reorder) {
        (ChipIDBehaviour::Ignore | ChipIDBehaviour::Check, false) => check_es(frame),
        (ChipIDBehaviour::Ignore | ChipIDBehaviour::Check, true) => check_es_reorder(frame),
        (ChipIDBehaviour::Filter, false) => check_es(frame) && check_chip_id(frame, chip_id),
        (ChipIDBehaviour::Filter, true) => {
            check_es_reorder(frame) && check_chip_id_reorder(frame, chip_id)
        }
    }
}

/// ITkPixV2 (RD53C) frame copy: split `data` into ES-terminated events and append them to
/// `buff`, stitching a continuation onto the last incomplete event. Rust port of the
/// `copy_single_fe_v2_*` family.
pub fn copy_single_fe_v2<C: EventCallback>(
    buff: &mut DecodeBuffer,
    data: &[u8],
    err_cb: &mut C,
    behaviour: ChipIDBehaviour,
    chip_id: u8,
    reorder: bool,
) {
    let frames = bytes_to_frames(data, err_cb);
    if frames.is_empty() {
        return;
    }

    let n_frames = frames.len();
    let mut cur_idx = 0usize;
    let mut first_evt = true;
    while cur_idx < n_frames {
        let next_idx = cur_idx + find_es(&frames[cur_idx..], behaviour, chip_id, reorder, err_cb);
        if next_idx == cur_idx {
            report_error(err_cb, EventErrorCode::WrongStateError);
            break;
        }
        let event = &frames[cur_idx..next_idx];
        let event_complete = event_is_complete_v2(*event.last().unwrap(), behaviour, chip_id, reorder);

        if first_evt && !buff.complete {
            if let Some(last) = buff.buffered_events.last_mut() {
                let old_size = last.len();
                copy_event(last, event, behaviour, chip_id, reorder);
                if last.len() != old_size {
                    buff.complete = event_complete;
                }
            } else {
                report_error(err_cb, EventErrorCode::WrongStateError);
            }
            first_evt = false;
        } else {
            let mut evt_vec = Vec::with_capacity(event.len());
            copy_event(&mut evt_vec, event, behaviour, chip_id, reorder);
            if !evt_vec.is_empty() {
                buff.complete = event_complete;
                buff.buffered_events.push(evt_vec);
            }
        }
        cur_idx = next_idx;
    }
}

fn v1_frame_starts<C: EventCallback>(
    frame: u64,
    behaviour: ChipIDBehaviour,
    chip_id: u8,
    reorder: bool,
    err_cb: &mut C,
    had_id_error: &mut bool,
) -> bool {
    match (behaviour, reorder) {
        (ChipIDBehaviour::Ignore, false) => check_ns(frame),
        (ChipIDBehaviour::Ignore, true) => check_ns_reorder(frame),
        (ChipIDBehaviour::Check, false) => {
            if !*had_id_error && !check_chip_id(frame, chip_id) {
                report_error(err_cb, EventErrorCode::InvalidChipId);
                *had_id_error = true;
            }
            check_ns(frame)
        }
        (ChipIDBehaviour::Check, true) => {
            if !*had_id_error && !check_chip_id_reorder(frame, chip_id) {
                report_error(err_cb, EventErrorCode::InvalidChipId);
                *had_id_error = true;
            }
            check_ns_reorder(frame)
        }
        (ChipIDBehaviour::Filter, false) => check_ns(frame) && check_chip_id(frame, chip_id),
        (ChipIDBehaviour::Filter, true) => {
            check_ns_reorder(frame) && check_chip_id_reorder(frame, chip_id)
        }
    }
}

fn v1_frame_relevant(frame: u64, behaviour: ChipIDBehaviour, chip_id: u8, reorder: bool) -> bool {
    match (behaviour, reorder) {
        (ChipIDBehaviour::Ignore | ChipIDBehaviour::Check, _) => true,
        (ChipIDBehaviour::Filter, false) => check_chip_id(frame, chip_id),
        (ChipIDBehaviour::Filter, true) => check_chip_id_reorder(frame, chip_id),
    }
}

/// ITkPixV1 (RD53B) frame copy: RD53B marks the *start* of an event with the NS bit, so events
/// are delimited by the next start frame. Rust port of the `copy_single_fe_v1_*` family.
pub fn copy_single_fe_v1<C: EventCallback>(
    buff: &mut DecodeBuffer,
    data: &[u8],
    err_cb: &mut C,
    behaviour: ChipIDBehaviour,
    chip_id: u8,
    reorder: bool,
) {
    let frames = bytes_to_frames(data, err_cb);
    if frames.is_empty() {
        return;
    }

    let mut had_id_error = false;
    for &frame in &frames {
        let frame_relevant = v1_frame_relevant(frame, behaviour, chip_id, reorder);
        let frame_starts =
            v1_frame_starts(frame, behaviour, chip_id, reorder, err_cb, &mut had_id_error);

        if frame_starts && !buff.complete && !buff.buffered_events.is_empty() {
            buff.complete = true;
        }

        if !frame_relevant {
            continue;
        }

        if buff.complete || buff.buffered_events.is_empty() {
            buff.buffered_events.push(Vec::new());
            buff.complete = false;
        }

        let last = buff.buffered_events.last_mut().unwrap();
        if reorder {
            last.push(frame.rotate_left(32));
        } else {
            last.push(frame);
        }
    }
}

/// Decode one complete event's worth of frames through the [`decode_stream`] state machine.
/// Rust port of `decode_full_event`.
pub fn decode_full_event<C: EventCallback, D: DebugEventCallback>(
    evt_data: &[u64],
    fmt: DataFormat,
    cb: &mut C,
    debug_cb: &mut D,
) {
    let frame_size = (64 - fmt.options.reserved_bits()) as usize;
    let mut prov = MemStreamProvider2::new(evt_data, frame_size);
    let mut state = DecStreamState::default();
    debug_cb.on_decode_begin(prov.get_context());
    decode_stream(&fmt, cb, &mut prov, debug_cb, &mut state);
    decode_stream_end(&fmt, cb, &mut prov, debug_cb, &mut state);
    debug_cb.on_decode_end();
}

/// Chip type + options bundle used by the V1/V2 decoders when building a [`DataFormat`].
#[inline]
#[must_use]
pub(crate) fn data_format(chip_type: ChipType, options: Options) -> DataFormat {
    DataFormat { chip_type, options }
}
