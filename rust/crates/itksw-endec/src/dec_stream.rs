//! Bit-stream decoder state machine. Rust port of `endec/DecStream2.hpp` (the active
//! decoder; the legacy class-based `DecStream.hpp` is unused and only its `MAX_QCOL`/
//! `MAX_QROW` constants are carried over).
//!
//! The C++ uses a `goto`-based resumable state machine so decoding can pause when the input
//! blocks mid-stream and resume on the next buffer. Here that is a `loop { match state }`
//! driving [`DecStreamState`], with each C++ label becoming a [`Step`] variant.

use crate::binary_tree;
use crate::callbacks_traits::{DebugEventCallback, DecStreamProvider, EventCallback, TokenType};
use crate::errors::{ErrorAction, ErrorContext, EventError, EventErrorCode, MemStreamState};
use crate::options::DataFormat;
use itksw_defs::{N_CCOL, N_COL_IN_CCOL, N_QROW, N_ROW_IN_QROW};

/// Maximum quarter-core column index (0-based).
pub const MAX_QCOL: i32 = N_CCOL - 1;
/// Maximum quarter-core row index (0-based).
pub const MAX_QROW: i32 = N_QROW - 1;

/// The decoder state (persisted between `decode_stream` calls so a stream split across input
/// buffers resumes correctly).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum DecState {
    /// Reading the event tag.
    Tag,
    /// First 3 bits of the ccol (indicating int-tag).
    Col1,
    /// Second 3 bits of the ccol.
    Col2,
    /// The two control bits.
    CtrlBits,
    /// The qrow byte.
    Row,
    /// The compressed hitmap.
    Hmap,
    /// The ToT field.
    Tots,
    /// End-of-stream cleanup.
    Eos,
    /// Finished.
    Done,
    /// Event aborted.
    Error,
}

/// Persistent decode state.
#[derive(Debug, Clone)]
pub struct DecStreamState {
    /// Whether an event is currently open (a matching `evt_done` is still owed).
    pub started_evt: bool,
    /// Current decoder state.
    pub state: DecState,
    internal_tag: bool,
    cur_qcol: i32,
    cur_qrow: i32,
    last_q_row: [i32; N_CCOL as usize],
    cur_is_last: bool,
    cur_is_neighbour: bool,
    cur_hitmap: u32,
    cur_hits: i32,
}

impl Default for DecStreamState {
    fn default() -> Self {
        let mut s = Self {
            started_evt: false,
            state: DecState::Tag,
            internal_tag: false,
            cur_qcol: 0,
            cur_qrow: 0,
            last_q_row: [-1; N_CCOL as usize],
            cur_is_last: true,
            cur_is_neighbour: false,
            cur_hitmap: 0,
            cur_hits: 0,
        };
        s.reset();
        s
    }
}

impl DecStreamState {
    /// Reset to the initial decoding state.
    pub fn reset(&mut self) {
        self.started_evt = false;
        self.state = DecState::Tag;
        self.internal_tag = false;
        self.cur_qcol = 0;
        self.cur_qrow = 0;
        self.last_q_row = [-1; N_CCOL as usize];
        self.cur_is_last = true;
        self.cur_is_neighbour = false;
        self.cur_hitmap = 0;
        self.cur_hits = 0;
    }

    /// The current decoder state.
    #[must_use]
    pub fn state(&self) -> DecState {
        self.state
    }
}

/// Build an [`ErrorContext`] for the given position and report the error through `cb.on_error`,
/// aborting the event if the callback requests it. Rust port of the two-argument C++
/// `throw_error`.
fn throw_error<C: EventCallback, S: DecStreamProvider>(
    state: &mut DecStreamState,
    cb: &mut C,
    source: &S,
    fmt: &DataFormat,
    position: MemStreamState,
    code: EventErrorCode,
) {
    let error = EventError {
        code,
        qcol: state.cur_qcol as u8,
        qrow: state.cur_qrow as u8,
    };
    let context = ErrorContext {
        stream: source.get_context(),
        position,
        format: *fmt,
    };
    if cb.on_error(error, Some(context)) == ErrorAction::DropEvent {
        if state.started_evt {
            cb.evt_done();
            state.started_evt = false;
        }
        state.state = DecState::Error;
    }
}

/// `throw_error` using the source's current position, matching the one-argument C++ overload.
fn throw_error_here<C: EventCallback, S: DecStreamProvider>(
    state: &mut DecStreamState,
    cb: &mut C,
    source: &S,
    fmt: &DataFormat,
    code: EventErrorCode,
) {
    let position = source.get_position();
    throw_error(state, cb, source, fmt, position, code);
}

fn on_token<S: DecStreamProvider, D: DebugEventCallback>(
    source: &S,
    debug_cb: &mut D,
    val: u64,
    n: usize,
    tt: TokenType,
) {
    debug_cb.on_token(val, n, tt, source.get_position());
}

fn decode_hitmap<S: DecStreamProvider, D: DebugEventCallback>(
    state: &mut DecStreamState,
    source: &mut S,
    debug_cb: &mut D,
) -> bool {
    let mut out = 0u64;
    if !source.peek(30, &mut out, true) {
        return false;
    }
    let len = binary_tree::decode(out as u32, &mut state.cur_hitmap);
    if !source.skip(len as usize) {
        return false;
    }
    on_token(source, debug_cb, out >> (30 - len), len as usize, TokenType::Hitmap);
    state.cur_hits = i32::from((state.cur_hitmap as u16).count_ones() as u8);
    true
}

fn decode_tots<C: EventCallback, S: DecStreamProvider, D: DebugEventCallback>(
    state: &mut DecStreamState,
    cb: &mut C,
    source: &mut S,
    debug_cb: &mut D,
    hitmap_only: bool,
) -> bool {
    let mut out = 0u64;
    if !hitmap_only {
        if !source.fetch((state.cur_hits * 4) as usize, &mut out) {
            return false;
        }
        on_token(source, debug_cb, out, (4 * state.cur_hits) as usize, TokenType::ToT);
    }

    if state.cur_qcol <= MAX_QCOL && state.cur_qrow <= MAX_QROW {
        let col_base = (state.cur_qcol * N_COL_IN_CCOL) as u16;
        let row_base = (state.cur_qrow * N_ROW_IN_QROW) as u16;
        let mut remaining = state.cur_hitmap;
        let mut hit_count = state.cur_hits;
        for _ in 0..state.cur_hits {
            let bit = remaining.trailing_zeros();
            remaining &= remaining - 1; // clear lowest set bit
            let col = col_base + (bit & 7) as u16;
            let row = row_base + (bit >> 3) as u16;
            hit_count -= 1;
            let tot = if hitmap_only {
                0
            } else {
                ((out >> (hit_count * 4)) & 0xf) as u16
            };
            cb.add_hit(col, row, tot);
        }
    }
    true
}

/// Validate the terminal state and emit a final `evt_done`. Rust port of `decode_stream_end`.
pub fn decode_stream_end<C: EventCallback, S: DecStreamProvider, D: DebugEventCallback>(
    fmt: &DataFormat,
    cb: &mut C,
    source: &mut S,
    _debug_cb: &mut D,
    state: &mut DecStreamState,
) {
    let opt = &fmt.options;
    if state.started_evt {
        let valid_end_state = if opt.en_eos {
            matches!(state.state, DecState::Eos | DecState::Done)
        } else {
            matches!(
                state.state,
                DecState::Eos | DecState::Done | DecState::Col1 | DecState::Col2
            )
        };
        if !valid_end_state {
            throw_error_here(state, cb, source, fmt, EventErrorCode::TruncatedStream);
        }
        cb.evt_done();
    }
    state.started_evt = false;
}

/// The internal step the state machine is executing (models the C++ `goto` labels).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum Step {
    ReadTag,
    ReadCol1,
    ReadCol2,
    ReadCtrlBits,
    ReadRow,
    ReadHitmap,
    ReadTots,
    FinishEos,
}

/// Decode until the input blocks or a terminal state is reached. Rust port of
/// `decode_stream`.
pub fn decode_stream<C: EventCallback, S: DecStreamProvider, D: DebugEventCallback>(
    fmt: &DataFormat,
    cb: &mut C,
    source: &mut S,
    debug_cb: &mut D,
    state: &mut DecStreamState,
) {
    let opt = &fmt.options;
    // Map the resumable state to the first step to execute.
    let mut step = match state.state {
        DecState::Tag => Step::ReadTag,
        DecState::Col1 => Step::ReadCol1,
        DecState::Col2 => Step::ReadCol2,
        DecState::CtrlBits => Step::ReadCtrlBits,
        DecState::Row => Step::ReadRow,
        DecState::Hmap => Step::ReadHitmap,
        DecState::Tots => Step::ReadTots,
        DecState::Eos => Step::FinishEos,
        DecState::Done | DecState::Error => return,
    };

    let mut out = 0u64;
    // Position captured before reading a token, so range errors report the token's start.
    let mut token_position = MemStreamState { index: 0, bit: 0 };

    loop {
        match step {
            Step::ReadTag => {
                if !source.fetch(8, &mut out) {
                    state.state = DecState::Tag;
                    return;
                }
                if state.internal_tag {
                    cb.evt_next((out & 0xff) as u8);
                    state.started_evt = true;
                    on_token(source, debug_cb, (0b111 << 8) | out, 11, TokenType::IntTag);
                } else {
                    cb.evt_init((out & 0xff) as u8);
                    state.started_evt = true;
                    on_token(source, debug_cb, out, 8, TokenType::Tag);
                }
                step = Step::ReadCol1;
            }

            Step::ReadCol1 => {
                if !state.cur_is_last {
                    step = Step::ReadCtrlBits;
                    continue;
                }
                token_position = source.get_position();
                if !source.fetch(3, &mut out) {
                    state.state = DecState::Col1;
                    return;
                }
                if out == 0b111 {
                    state.reset();
                    state.internal_tag = true;
                    cb.evt_done();
                    state.started_evt = false;
                    step = Step::ReadTag;
                    continue;
                }
                state.cur_qcol = (out as i32) << 3;
                step = Step::ReadCol2;
            }

            Step::ReadCol2 => {
                if !source.fetch(3, &mut out) {
                    state.state = DecState::Col2;
                    return;
                }
                state.cur_qcol |= out as i32;
                if state.cur_qcol == 0 {
                    step = Step::FinishEos;
                    continue;
                }
                state.cur_qcol -= 1;
                on_token(source, debug_cb, state.cur_qcol as u64, 6, TokenType::CCol);
                if state.cur_qcol > MAX_QCOL {
                    throw_error(state, cb, source, fmt, token_position, EventErrorCode::QcolRangeError);
                    if state.state == DecState::Error {
                        return;
                    }
                    state.cur_qcol = 0;
                }
                step = Step::ReadCtrlBits;
            }

            Step::ReadCtrlBits => {
                if !source.fetch(2, &mut out) {
                    state.state = DecState::CtrlBits;
                    return;
                }
                on_token(source, debug_cb, out, 2, TokenType::Ctrl);
                state.cur_is_last = (out & 0b10) != 0;
                state.cur_is_neighbour = (out & 0b01) != 0;
                step = Step::ReadRow;
            }

            Step::ReadRow => {
                if state.cur_is_neighbour {
                    let mut last = state.last_q_row[state.cur_qcol as usize];
                    if last < 0 {
                        throw_error_here(state, cb, source, fmt, EventErrorCode::QrowOrderError);
                        if state.state == DecState::Error {
                            return;
                        }
                        last = 0;
                    }
                    state.cur_qrow = last + 1;
                    state.last_q_row[state.cur_qcol as usize] += 1;
                } else {
                    token_position = source.get_position();
                    if !source.fetch(8, &mut out) {
                        state.state = DecState::Row;
                        return;
                    }
                    if out as i32 > MAX_QROW {
                        throw_error(state, cb, source, fmt, token_position, EventErrorCode::QrowRangeError);
                        if state.state == DecState::Error {
                            return;
                        }
                    }
                    on_token(source, debug_cb, out, 8, TokenType::QRow);
                    state.cur_qrow = out as i32;
                    state.last_q_row[state.cur_qcol as usize] = state.cur_qrow;
                }
                step = Step::ReadHitmap;
            }

            Step::ReadHitmap => {
                if !decode_hitmap(state, source, debug_cb) {
                    state.state = DecState::Hmap;
                    return;
                }
                if opt.drop_tot {
                    let ok = decode_tots(state, cb, source, debug_cb, true);
                    debug_assert!(ok);
                    if state.state == DecState::Error {
                        return;
                    }
                    // After hitmap-only, fall through to the last/ctrl decision.
                    step = if state.cur_is_last {
                        Step::ReadCol1
                    } else {
                        Step::ReadCtrlBits
                    };
                } else {
                    step = Step::ReadTots;
                }
            }

            Step::ReadTots => {
                if !decode_tots(state, cb, source, debug_cb, false) {
                    state.state = DecState::Tots;
                    return;
                }
                if state.state == DecState::Error {
                    return;
                }
                step = if state.cur_is_last {
                    Step::ReadCol1
                } else {
                    Step::ReadCtrlBits
                };
            }

            Step::FinishEos => {
                state.state = DecState::Eos;
                if let Some(code) = source.reached_eos() {
                    throw_error_here(state, cb, source, fmt, code);
                    if state.state == DecState::Error {
                        return;
                    }
                }
                cb.evt_done();
                state.started_evt = false;
                state.state = DecState::Done;
                return;
            }
        }
    }
}
