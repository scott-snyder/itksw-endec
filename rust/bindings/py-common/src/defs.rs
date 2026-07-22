//! `_defs` module contents (chip constants, ChipType, bit/chip helpers).

use itksw_defs as defs;
use pyo3::prelude::*;

/// `ChipType` enum shared across modules (`_defs` exposes it; `_endec` reuses it via the
/// package `__init__`). Order matches the C++ `RD53C`, `RD53B`.
#[pyclass(name = "ChipType", eq, eq_int, module = "itksw.pix.defs")]
#[derive(Clone, Copy, PartialEq, Eq)]
pub enum ChipType {
    RD53C,
    RD53B,
}

impl From<ChipType> for defs::ChipType {
    fn from(c: ChipType) -> Self {
        match c {
            ChipType::RD53C => defs::ChipType::Rd53c,
            ChipType::RD53B => defs::ChipType::Rd53b,
        }
    }
}

impl From<defs::ChipType> for ChipType {
    fn from(c: defs::ChipType) -> Self {
        match c {
            defs::ChipType::Rd53c => ChipType::RD53C,
            defs::ChipType::Rd53b => ChipType::RD53B,
        }
    }
}

#[pymethods]
impl ChipType {
    /// The member name (`"RD53C"` / `"RD53B"`), matching the nanobind enum's `.name`.
    #[getter]
    fn name(&self) -> &'static str {
        match self {
            ChipType::RD53C => "RD53C",
            ChipType::RD53B => "RD53B",
        }
    }
}

#[pyclass(name = "ItkChip")]
struct ItkChip;

#[pymethods]
impl ItkChip {
    #[classattr]
    #[allow(non_snake_case)]
    fn nCol() -> usize {
        defs::N_COL as usize
    }
    #[classattr]
    #[allow(non_snake_case)]
    fn nRow() -> usize {
        defs::N_ROW as usize
    }
    #[classattr]
    #[allow(non_snake_case)]
    fn nColInCCol() -> usize {
        defs::N_COL_IN_CCOL as usize
    }
    #[classattr]
    #[allow(non_snake_case)]
    fn nRowInQRow() -> usize {
        defs::N_ROW_IN_QROW as usize
    }
    #[classattr]
    #[allow(non_snake_case)]
    fn nCCol() -> usize {
        defs::N_CCOL as usize
    }
    #[classattr]
    #[allow(non_snake_case)]
    fn nQRow() -> usize {
        defs::N_QROW as usize
    }
    #[classattr]
    #[allow(non_snake_case)]
    fn nPixels() -> usize {
        defs::N_PIXELS as usize
    }
    #[classattr]
    #[allow(non_snake_case)]
    fn ZeroToT() -> u8 {
        defs::ZERO_TOT
    }
    #[classattr]
    #[allow(non_snake_case)]
    fn QCoreZeroToT() -> u64 {
        defs::QCORE_ZERO_TOT
    }
}

#[pyfunction]
fn mask(n: usize) -> u64 {
    defs::mask(n)
}
#[pyfunction]
fn align_msb(lsb: u64, lsb_bits: i32) -> u64 {
    defs::align_msb(lsb, lsb_bits)
}
#[pyfunction]
fn lsb_head(bits: u64, n_bits: i32, n_extract: i32) -> u64 {
    defs::lsb_head(bits, n_bits, n_extract)
}
#[pyfunction]
fn insert_lsb_in_msb(dest: u64, dest_bits: i32, insert_lsb: u64, insert_bits: i32) -> u64 {
    defs::insert_lsb_in_msb(dest, dest_bits, insert_lsb, insert_bits)
}
#[pyfunction]
fn bit_extract(val: u64, from: usize, downto: usize) -> u64 {
    defs::bit_extract(val, from, downto)
}
#[pyfunction]
fn bit_set(val: u64, from: usize, downto: usize, new_val_lsb: u64) -> u64 {
    defs::bit_set(val, from, downto, new_val_lsb)
}
#[pyfunction]
fn bit_flip(val: u64, idx: usize) -> u64 {
    defs::bit_flip(val, idx)
}
#[pyfunction]
fn read_chip_id(frame: u64) -> u8 {
    defs::read_chip_id(frame)
}
#[pyfunction]
fn check_chip_id(frame: u64, allowed_mask: u8) -> bool {
    defs::check_chip_id(frame, allowed_mask)
}
#[pyfunction]
fn read_header(frame: u64) -> u8 {
    defs::read_header(frame)
}
#[pyfunction]
#[pyo3(signature = (buffer, start_index, chip_id_mask = 0b1111))]
fn find_eos_rd53b(buffer: Vec<u64>, start_index: usize, chip_id_mask: u8) -> Option<usize> {
    if buffer.is_empty() {
        return None;
    }
    defs::find_eos_rd53b(&buffer, start_index, chip_id_mask)
}
#[pyfunction]
#[pyo3(signature = (buffer, start_index, chip_id_mask = 0b1111))]
fn find_eos_rd53c(buffer: Vec<u64>, start_index: usize, chip_id_mask: u8) -> Option<usize> {
    if buffer.is_empty() {
        return None;
    }
    defs::find_eos_rd53c(&buffer, start_index, chip_id_mask)
}
#[pyfunction]
fn global_to_qcore(col: i32, row: i32) -> (i32, i32, i32, i32) {
    defs::global_to_qcore(col, row)
}
#[pyfunction]
fn qcore_to_global(qcol: i32, qrow: i32, qcol_off: i32, qrow_off: i32) -> (i32, i32) {
    defs::qcore_to_global(qcol, qrow, qcol_off, qrow_off)
}
#[pyfunction]
fn qcore_offset_to_index(qcol_off: i32, qrow_off: i32) -> i32 {
    defs::qcore_offset_to_index(qcol_off, qrow_off)
}
#[pyfunction]
fn qcore_index_to_offset(index: i32) -> (i32, i32) {
    defs::qcore_index_to_offset(index)
}
#[pyfunction]
fn qtot_set_hit(qtot: u64, col_off: i32, row_off: i32, tot: u8) -> u64 {
    defs::qtot_set_hit(qtot, col_off, row_off, tot)
}
#[pyfunction]
fn qtot_get_hit(qtot: u64, col_off: i32, row_off: i32) -> u8 {
    defs::qtot_get_hit(qtot, col_off, row_off)
}
#[pyfunction]
fn hitmap_from_qtot(qtot: u64) -> u16 {
    defs::hitmap_from_qtot(qtot)
}
#[pyfunction]
fn iterate_hitmap(hitmap: u16, fn_: Bound<'_, PyAny>) -> PyResult<()> {
    let mut err: Option<PyErr> = None;
    defs::iterate_hitmap(hitmap, |col_off, row_off| {
        if err.is_none() {
            if let Err(e) = fn_.call1((col_off, row_off)) {
                err = Some(e);
            }
        }
    });
    err.map_or(Ok(()), Err)
}
#[pyfunction]
fn iterate_qtot(qtot: u64, fn_: Bound<'_, PyAny>) -> PyResult<()> {
    let mut err: Option<PyErr> = None;
    defs::iterate_qtot(qtot, |col_off, row_off, tot| {
        if err.is_none() {
            if let Err(e) = fn_.call1((col_off, row_off, tot)) {
                err = Some(e);
            }
        }
    });
    err.map_or(Ok(()), Err)
}
#[pyfunction]
fn hitmap_count_hits(hitmap: u16) -> i32 {
    defs::hitmap_count_hits(hitmap)
}

/// Register everything into the `_defs` module.
pub fn register(m: &Bound<'_, PyModule>) -> PyResult<()> {
    m.add_class::<ItkChip>()?;
    m.add_class::<ChipType>()?;
    m.add("RD53C", ChipType::RD53C)?;
    m.add("RD53B", ChipType::RD53B)?;
    m.add("ZERO_TOT", defs::ZERO_TOT)?;
    m.add("QCORE_ZERO_TOT", defs::QCORE_ZERO_TOT)?;

    m.add_function(wrap_pyfunction!(mask, m)?)?;
    m.add_function(wrap_pyfunction!(align_msb, m)?)?;
    m.add_function(wrap_pyfunction!(lsb_head, m)?)?;
    m.add_function(wrap_pyfunction!(insert_lsb_in_msb, m)?)?;
    m.add_function(wrap_pyfunction!(bit_extract, m)?)?;
    m.add_function(wrap_pyfunction!(bit_set, m)?)?;
    m.add_function(wrap_pyfunction!(bit_flip, m)?)?;
    m.add_function(wrap_pyfunction!(read_chip_id, m)?)?;
    m.add_function(wrap_pyfunction!(check_chip_id, m)?)?;
    m.add_function(wrap_pyfunction!(read_header, m)?)?;
    m.add_function(wrap_pyfunction!(find_eos_rd53b, m)?)?;
    m.add_function(wrap_pyfunction!(find_eos_rd53c, m)?)?;
    m.add_function(wrap_pyfunction!(global_to_qcore, m)?)?;
    m.add_function(wrap_pyfunction!(qcore_to_global, m)?)?;
    m.add_function(wrap_pyfunction!(qcore_offset_to_index, m)?)?;
    m.add_function(wrap_pyfunction!(qcore_index_to_offset, m)?)?;
    m.add_function(wrap_pyfunction!(qtot_set_hit, m)?)?;
    m.add_function(wrap_pyfunction!(qtot_get_hit, m)?)?;
    m.add_function(wrap_pyfunction!(hitmap_from_qtot, m)?)?;
    m.add_function(wrap_pyfunction!(iterate_hitmap, m)?)?;
    m.add_function(wrap_pyfunction!(iterate_qtot, m)?)?;
    m.add_function(wrap_pyfunction!(hitmap_count_hits, m)?)?;
    Ok(())
}
