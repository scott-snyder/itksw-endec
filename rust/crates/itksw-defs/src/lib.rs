//! `itksw-defs`: ITkPix chip definitions and low-level bit/coordinate utilities.
//!
//! Rust port of the C++ `itksw::pix::defs` layer (`itksw/pix/defs/*.hpp`). This is the
//! bottom of the dependency stack: it has no dependencies on `itksw-ds` or `itksw-endec`,
//! mirroring the layering the C++ project enforces with `tests/check_layering.sh`.

pub mod bit_utils;
pub mod chip_utils;
pub mod itk_chip;

pub use bit_utils::{
    align_msb, bit_check, bit_extract, bit_flip, bit_set, insert_lsb_in_msb, lsb_head, mask,
};
pub use chip_utils::{
    check_chip_id, find_eos_rd53b, find_eos_rd53c, global_to_qcore, hitmap_count_hits,
    hitmap_from_qtot, iterate_hitmap, iterate_qtot, qcore_index_to_offset, qcore_offset_to_index,
    qcore_to_global, qtot_get_hit, qtot_set_hit, read_chip_id, read_header, QCORE_ZERO_TOT,
    ZERO_TOT,
};
pub use itk_chip::{
    iterate_by_q_core, iterate_q_core, ChipType, N_CCOL, N_COL, N_COL_IN_CCOL, N_PIXELS, N_QROW,
    N_ROW, N_ROW_IN_QROW,
};
