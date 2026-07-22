// Python enum members must keep their C++ SCREAMING_CASE names (e.g. `HIT_COUNT`,
// `QCOL_RANGE_ERROR`), so allow non-camel-case enum variants crate-wide.
#![allow(non_camel_case_types)]

//! Shared PyO3 class/function definitions for the three `itksw.pix` extension modules.
//!
//! The `_defs`, `_ds`, `_endec` cdylib crates are thin `#[pymodule]` shells that call the
//! `register` function in the matching submodule here. Keeping every `#[pyclass]` in one rlib
//! lets `_endec` accept `_ds`'s `HitMap`/`HitVec` objects directly (they are the same Rust
//! type), which cross-crate `#[pyclass]`es could not.

pub mod defs;
pub mod ds;
pub mod endec;
