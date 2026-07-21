//! `_endec` module contents (Options, DataFormat, Encoder, decoder + callbacks).

use std::cell::RefCell;
use std::rc::Rc;

use itksw_defs::ChipType as RsChipType;
use itksw_endec::{
    BitFlipper, DataFormat, DebugEventVoid, DecEngine, Encoder, EventCallback, EventError,
    EventErrorCode, EventRecord, HistogramCallback, HitMapRecordCallback, HitVecRecordCallback,
    Options, OutputError, OutputErrorCode, EVENT_ERROR_COUNT, OUTPUT_ERROR_COUNT,
};
use pyo3::prelude::*;

use crate::ds::{PyChipHistograms, PyHit, PyHitMap, PyHitVec};
use crate::defs::ChipType;

// `PyHitMap`/`PyHitVec` are referenced by the record-callback macro's `hits` getter to wrap
// decoded containers for return to Python.

// ---- Options / DataFormat / EncoderOptions ----

#[pyclass(name = "Options")]
#[derive(Clone)]
pub struct PyOptions {
    pub inner: Options,
}

#[pymethods]
impl PyOptions {
    #[new]
    fn new() -> Self {
        Self { inner: Options::default() }
    }
    fn __repr__(&self) -> String {
        self.inner.to_string()
    }
    #[getter]
    fn en_chip_id(&self) -> bool {
        self.inner.en_chip_id
    }
    #[setter]
    fn set_en_chip_id(&mut self, v: bool) {
        self.inner.en_chip_id = v;
    }
    #[getter]
    fn en_l1id(&self) -> bool {
        self.inner.en_l1id
    }
    #[setter]
    fn set_en_l1id(&mut self, v: bool) {
        self.inner.en_l1id = v;
    }
    #[getter]
    fn en_bcid(&self) -> bool {
        self.inner.en_bcid
    }
    #[setter]
    fn set_en_bcid(&mut self, v: bool) {
        self.inner.en_bcid = v;
    }
    #[getter]
    fn en_crc(&self) -> bool {
        self.inner.en_crc
    }
    #[setter]
    fn set_en_crc(&mut self, v: bool) {
        self.inner.en_crc = v;
    }
    #[getter]
    fn en_eos(&self) -> bool {
        self.inner.en_eos
    }
    #[setter]
    fn set_en_eos(&mut self, v: bool) {
        self.inner.en_eos = v;
    }
    #[getter]
    fn drop_tot(&self) -> bool {
        self.inner.drop_tot
    }
    #[setter]
    fn set_drop_tot(&mut self, v: bool) {
        self.inner.drop_tot = v;
    }
    #[getter]
    fn raw_hitmap(&self) -> bool {
        self.inner.raw_hitmap
    }
    #[setter]
    fn set_raw_hitmap(&mut self, v: bool) {
        self.inner.raw_hitmap = v;
    }
}

#[pyclass(name = "DataFormat")]
#[derive(Clone)]
pub struct PyDataFormat {
    pub inner: DataFormat,
}

#[pymethods]
impl PyDataFormat {
    #[new]
    #[pyo3(signature = (chip_type = None, options = None))]
    fn new(chip_type: Option<ChipType>, options: Option<PyOptions>) -> Self {
        let mut inner = DataFormat::default();
        if let Some(ct) = chip_type {
            inner.chip_type = ct.into();
        }
        if let Some(o) = options {
            inner.options = o.inner;
        }
        Self { inner }
    }
    fn __repr__(&self) -> String {
        let ct = match self.inner.chip_type {
            RsChipType::Rd53b => "RD53B",
            RsChipType::Rd53c => "RD53C",
        };
        format!("DataFormat(chip_type={ct})")
    }
    fn __eq__(&self, other: &PyDataFormat) -> bool {
        self.inner == other.inner
    }
    fn __ne__(&self, other: &PyDataFormat) -> bool {
        self.inner != other.inner
    }
    #[getter]
    fn chip_type(&self) -> ChipType {
        self.inner.chip_type.into()
    }
    #[setter]
    fn set_chip_type(&mut self, v: ChipType) {
        self.inner.chip_type = v.into();
    }
    #[getter]
    fn options(&self) -> PyOptions {
        PyOptions { inner: self.inner.options }
    }
    #[setter]
    fn set_options(&mut self, v: PyOptions) {
        self.inner.options = v.inner;
    }
}

#[pyclass(name = "EncoderOptions")]
#[derive(Clone)]
pub struct PyEncoderOptions {
    pub inner: itksw_endec::EncoderOptions,
}

#[pymethods]
impl PyEncoderOptions {
    #[new]
    fn new() -> Self {
        Self { inner: itksw_endec::EncoderOptions::default() }
    }
    #[getter]
    fn chip_type(&self) -> ChipType {
        self.inner.chip_type.into()
    }
    #[setter]
    fn set_chip_type(&mut self, v: ChipType) {
        self.inner.chip_type = v.into();
    }
    #[getter]
    fn chip_id(&self) -> u8 {
        self.inner.chip_id
    }
    #[setter]
    fn set_chip_id(&mut self, v: u8) {
        self.inner.chip_id = v;
    }
}

// ---- error codes + structs ----

#[pyclass(name = "OutputErrorCode", eq, eq_int)]
#[derive(Clone, Copy, PartialEq, Eq)]
pub enum PyOutputErrorCode {
    UNDEFINED,
    QCOL_RANGE_ERROR,
    QROW_RANGE_ERROR,
    QROW_ORDER_ERROR,
    WRONG_STATE_ERROR,
    TOT_NOHIT_ERROR,
}

impl From<OutputErrorCode> for PyOutputErrorCode {
    fn from(c: OutputErrorCode) -> Self {
        match c {
            OutputErrorCode::Undefined => Self::UNDEFINED,
            OutputErrorCode::QcolRangeError => Self::QCOL_RANGE_ERROR,
            OutputErrorCode::QrowRangeError => Self::QROW_RANGE_ERROR,
            OutputErrorCode::QrowOrderError => Self::QROW_ORDER_ERROR,
            OutputErrorCode::WrongStateError => Self::WRONG_STATE_ERROR,
            OutputErrorCode::TotNohitError => Self::TOT_NOHIT_ERROR,
        }
    }
}
impl From<PyOutputErrorCode> for OutputErrorCode {
    fn from(c: PyOutputErrorCode) -> Self {
        match c {
            PyOutputErrorCode::UNDEFINED => Self::Undefined,
            PyOutputErrorCode::QCOL_RANGE_ERROR => Self::QcolRangeError,
            PyOutputErrorCode::QROW_RANGE_ERROR => Self::QrowRangeError,
            PyOutputErrorCode::QROW_ORDER_ERROR => Self::QrowOrderError,
            PyOutputErrorCode::WRONG_STATE_ERROR => Self::WrongStateError,
            PyOutputErrorCode::TOT_NOHIT_ERROR => Self::TotNohitError,
        }
    }
}

#[pymethods]
impl PyOutputErrorCode {
    /// Member name matching the nanobind enum's `.name`.
    #[getter]
    fn name(&self) -> &'static str {
        OutputErrorCode::from(*self).name()
    }
}

#[pyclass(name = "OutputError")]
#[derive(Clone)]
pub struct PyOutputError {
    pub inner: OutputError,
}

#[pymethods]
impl PyOutputError {
    #[new]
    fn new() -> Self {
        Self { inner: OutputError { code: OutputErrorCode::Undefined, qcol: 0, qrow: 0 } }
    }
    fn __repr__(&self) -> String {
        self.inner.to_string()
    }
    #[getter]
    fn code(&self) -> PyOutputErrorCode {
        self.inner.code.into()
    }
    #[setter]
    fn set_code(&mut self, v: PyOutputErrorCode) {
        self.inner.code = v.into();
    }
    #[getter]
    fn qcol(&self) -> u8 {
        self.inner.qcol
    }
    #[setter]
    fn set_qcol(&mut self, v: u8) {
        self.inner.qcol = v;
    }
    #[getter]
    fn qrow(&self) -> u8 {
        self.inner.qrow
    }
    #[setter]
    fn set_qrow(&mut self, v: u8) {
        self.inner.qrow = v;
    }
}

#[pyclass(name = "EventErrorCode", eq, eq_int)]
#[derive(Clone, Copy, PartialEq, Eq)]
pub enum PyEventErrorCode {
    UNDEFINED,
    DROPPED_FRAMES,
    NO_ZERO_CCOL,
    TRUNCATED_STREAM,
    QCOL_RANGE_ERROR,
    QROW_RANGE_ERROR,
    QROW_NOT_ASSIGNED,
    QROW_ORDER_ERROR,
    WRONG_STATE_ERROR,
    DATA_AFTER_EOS,
    TOT_NOHIT_ERROR,
    NON_64_BIT_ROUND_PACKET,
    INVALID_CHIP_ID,
    INVALID_SETTINGS,
}

impl From<EventErrorCode> for PyEventErrorCode {
    fn from(c: EventErrorCode) -> Self {
        match c {
            EventErrorCode::Undefined => Self::UNDEFINED,
            EventErrorCode::DroppedFrames => Self::DROPPED_FRAMES,
            EventErrorCode::NoZeroCcol => Self::NO_ZERO_CCOL,
            EventErrorCode::TruncatedStream => Self::TRUNCATED_STREAM,
            EventErrorCode::QcolRangeError => Self::QCOL_RANGE_ERROR,
            EventErrorCode::QrowRangeError => Self::QROW_RANGE_ERROR,
            EventErrorCode::QrowNotAssigned => Self::QROW_NOT_ASSIGNED,
            EventErrorCode::QrowOrderError => Self::QROW_ORDER_ERROR,
            EventErrorCode::WrongStateError => Self::WRONG_STATE_ERROR,
            EventErrorCode::DataAfterEos => Self::DATA_AFTER_EOS,
            EventErrorCode::TotNohitError => Self::TOT_NOHIT_ERROR,
            EventErrorCode::Non64BitRoundPacket => Self::NON_64_BIT_ROUND_PACKET,
            EventErrorCode::InvalidChipId => Self::INVALID_CHIP_ID,
            EventErrorCode::InvalidSettings => Self::INVALID_SETTINGS,
        }
    }
}
impl From<PyEventErrorCode> for EventErrorCode {
    fn from(c: PyEventErrorCode) -> Self {
        match c {
            PyEventErrorCode::UNDEFINED => Self::Undefined,
            PyEventErrorCode::DROPPED_FRAMES => Self::DroppedFrames,
            PyEventErrorCode::NO_ZERO_CCOL => Self::NoZeroCcol,
            PyEventErrorCode::TRUNCATED_STREAM => Self::TruncatedStream,
            PyEventErrorCode::QCOL_RANGE_ERROR => Self::QcolRangeError,
            PyEventErrorCode::QROW_RANGE_ERROR => Self::QrowRangeError,
            PyEventErrorCode::QROW_NOT_ASSIGNED => Self::QrowNotAssigned,
            PyEventErrorCode::QROW_ORDER_ERROR => Self::QrowOrderError,
            PyEventErrorCode::WRONG_STATE_ERROR => Self::WrongStateError,
            PyEventErrorCode::DATA_AFTER_EOS => Self::DataAfterEos,
            PyEventErrorCode::TOT_NOHIT_ERROR => Self::TotNohitError,
            PyEventErrorCode::NON_64_BIT_ROUND_PACKET => Self::Non64BitRoundPacket,
            PyEventErrorCode::INVALID_CHIP_ID => Self::InvalidChipId,
            PyEventErrorCode::INVALID_SETTINGS => Self::InvalidSettings,
        }
    }
}

#[pymethods]
impl PyEventErrorCode {
    /// Member name matching the nanobind enum's `.name`.
    #[getter]
    fn name(&self) -> &'static str {
        EventErrorCode::from(*self).name()
    }
}

#[pyclass(name = "EventError")]
#[derive(Clone)]
pub struct PyEventError {
    pub inner: EventError,
}

#[pymethods]
impl PyEventError {
    #[new]
    fn new() -> Self {
        Self { inner: EventError { code: EventErrorCode::Undefined, qcol: 0, qrow: 0 } }
    }
    fn __repr__(&self) -> String {
        self.inner.to_string()
    }
    #[getter]
    fn code(&self) -> PyEventErrorCode {
        self.inner.code.into()
    }
    #[setter]
    fn set_code(&mut self, v: PyEventErrorCode) {
        self.inner.code = v.into();
    }
    #[getter]
    fn qcol(&self) -> u8 {
        self.inner.qcol
    }
    #[setter]
    fn set_qcol(&mut self, v: u8) {
        self.inner.qcol = v;
    }
    #[getter]
    fn qrow(&self) -> u8 {
        self.inner.qrow
    }
    #[setter]
    fn set_qrow(&mut self, v: u8) {
        self.inner.qrow = v;
    }
}

// ---- Encoder ----

#[pyclass(name = "Encoder")]
pub struct PyEncoder {
    inner: Encoder,
}

#[pymethods]
impl PyEncoder {
    #[new]
    fn new(options: &PyOptions, encoder_options: &PyEncoderOptions) -> Self {
        Self { inner: Encoder::new(options.inner, encoder_options.inner) }
    }
    fn initialize(&mut self) {
        self.inner.initialize();
    }
    fn finalize(&mut self) {
        self.inner.finalize();
    }
    /// `encode(tag, hits)` accepting a HitMap or HitVec (dispatched by type). A `HitMap` uses
    /// the qcore-ordered encode path and a `HitVec` the row-sorted path, matching the C++
    /// overloads.
    fn encode(&mut self, tag: u8, hits: Bound<'_, PyAny>) -> PyResult<()> {
        if let Ok(hm) = hits.extract::<PyRef<'_, PyHitMap>>() {
            self.inner.encode_hitmap(tag, &hm.inner);
            return Ok(());
        }
        if let Ok(hv) = hits.extract::<PyRef<'_, PyHitVec>>() {
            self.inner.encode_hitvec(tag, &hv.inner);
            return Ok(());
        }
        if let Ok(list) = hits.extract::<Vec<PyRef<'_, PyHit>>>() {
            let raw: Vec<_> = list.iter().map(|h| h.inner).collect();
            self.inner.encode_hits(tag, &raw);
            return Ok(());
        }
        Err(pyo3::exceptions::PyTypeError::new_err(
            "encode expects a HitMap, HitVec, or list of Hit",
        ))
    }
    fn clear(&mut self) {
        self.inner.clear();
    }
    fn get_data(&self) -> Vec<u64> {
        self.inner.get_data().to_vec()
    }
    fn get_errors(&self) -> Vec<PyOutputError> {
        self.inner
            .get_errors()
            .iter()
            .map(|&e| PyOutputError { inner: e })
            .collect()
    }
}

// ---- BitFlipper ----

#[pyclass(name = "BitFlipper")]
pub struct PyBitFlipper {
    inner: BitFlipper,
}

#[pymethods]
impl PyBitFlipper {
    #[new]
    fn new(seed: u32, bit_error_rate: f64) -> Self {
        Self { inner: BitFlipper::new(seed, bit_error_rate) }
    }
    fn set_ber(&mut self, bit_error_rate: f64) {
        self.inner.set_ber(bit_error_rate);
    }
    fn get_flip_count(&self) -> usize {
        self.inner.get_flip_count()
    }
    fn get_bit_count(&self) -> usize {
        self.inner.get_bit_count()
    }
    /// Flip bits in a copy of `frames` and return the modified vector.
    fn flip(&mut self, mut frames: Vec<u64>) -> Vec<u64> {
        self.inner.flip(&mut frames);
        frames
    }
}

// ---- Decoder (returned by make_decoder) ----

/// Kinds of shared callback a decoder can drive.
enum SharedCallback {
    Histogram(Rc<RefCell<HistogramCallback>>),
    HitVec(Rc<RefCell<HitVecRecordCallback>>),
    HitMap(Rc<RefCell<HitMapRecordCallback>>),
}

/// The object returned by `make_decoder`, mirroring the C++ `intf::DecCore`. It shares its
/// callback with the originating Python callback object via `Rc<RefCell<..>>`.
#[pyclass(name = "DecCore", unsendable)]
pub struct PyDecCore {
    engine: DecEngine,
    debug: DebugEventVoid,
    cb: SharedCallback,
}

/// Run one engine operation against whichever concrete callback is shared, monomorphizing the
/// generic `DecEngine` method per callback type (a `&mut dyn` would not satisfy the `C:
/// EventCallback` bound).
macro_rules! with_engine {
    ($self:ident, |$e:ident, $cb:ident, $d:ident| $body:expr) => {{
        let $e = &mut $self.engine;
        let $d = &mut $self.debug;
        match &$self.cb {
            SharedCallback::Histogram(rc) => {
                let mut guard = rc.borrow_mut();
                let $cb = &mut *guard;
                $body
            }
            SharedCallback::HitVec(rc) => {
                let mut guard = rc.borrow_mut();
                let $cb = &mut *guard;
                $body
            }
            SharedCallback::HitMap(rc) => {
                let mut guard = rc.borrow_mut();
                let $cb = &mut *guard;
                $body
            }
        }
    }};
}

#[pymethods]
impl PyDecCore {
    fn initialize(&mut self) {
        self.engine.initialize();
    }
    fn finalize(&mut self) {
        with_engine!(self, |e, cb, d| e.finalize(cb, d));
    }
    fn set_chip_id_filter(&mut self, filter: u8) {
        self.engine.set_chip_id_filter(filter);
    }
    fn set_chip_id(&mut self, chip_id: u8) {
        self.engine.set_chip_id_filter(1u8 << chip_id);
    }
    /// `decode(word)` or `decode(list_of_words)`.
    fn decode(&mut self, data: Bound<'_, PyAny>) -> PyResult<()> {
        if let Ok(word) = data.extract::<u64>() {
            with_engine!(self, |e, cb, d| e.decode_word(cb, d, word));
            return Ok(());
        }
        if let Ok(words) = data.extract::<Vec<u64>>() {
            with_engine!(self, |e, cb, d| e.decode_frames(cb, d, &words));
            return Ok(());
        }
        Err(pyo3::exceptions::PyTypeError::new_err(
            "decode expects an int or a list of ints",
        ))
    }
}

// ---- HistogramCallback ----

#[pyclass(name = "HistogramCallback", unsendable)]
pub struct PyHistogramCallback {
    inner: Rc<RefCell<HistogramCallback>>,
}

#[pymethods]
impl PyHistogramCallback {
    #[new]
    #[pyo3(signature = (pixel_mode = crate::ds::PyPixelStorageMode::FULL))]
    fn new(pixel_mode: crate::ds::PyPixelStorageMode) -> Self {
        Self {
            inner: Rc::new(RefCell::new(HistogramCallback::new(pixel_mode.into()))),
        }
    }
    fn evt_init(&mut self, tag: u8) {
        self.inner.borrow_mut().evt_init(tag);
    }
    fn evt_next(&mut self, tag: u8) {
        self.inner.borrow_mut().evt_next(tag);
    }
    fn evt_done(&mut self) {
        self.inner.borrow_mut().evt_done();
    }
    fn add_hit(&mut self, col: u16, row: u16, tot: u16) {
        self.inner.borrow_mut().add_hit(col, row, tot);
    }
    fn add_hmap(&mut self, qcol: u8, qrow: u8, hmap: u16, tots: u64) {
        self.inner.borrow_mut().add_hmap(qcol, qrow, hmap, tots);
    }
    fn add_qcore(&mut self, qcol: u8, qrow: u8, qtot: u64) {
        self.inner.borrow_mut().add_qcore(qcol, qrow, qtot);
    }
    fn on_error(&mut self, error: &PyEventError) -> u8 {
        self.inner.borrow_mut().on_error(error.inner, None).to_code()
    }
    #[pyo3(signature = (opt, chip_type = ChipType::RD53C))]
    fn make_decoder(&self, opt: &PyOptions, chip_type: ChipType) -> PyDecCore {
        PyDecCore {
            engine: DecEngine::new(DataFormat { chip_type: chip_type.into(), options: opt.inner }),
            debug: DebugEventVoid,
            cb: SharedCallback::Histogram(Rc::clone(&self.inner)),
        }
    }
    #[getter]
    fn histograms(&self) -> PyChipHistograms {
        PyChipHistograms { inner: self.inner.borrow().histograms.clone() }
    }
}

// ---- Record callbacks (HitVec / HitMap specializations) ----

macro_rules! record_callback {
    ($py_cb:ident, $py_rec:ident, $py_drain:ident, $rec_name:literal, $drain_name:literal, $cb_name:literal, $rs_cb:ty, $hit_container:ty, $py_hit_wrap:ident, $shared:ident) => {
        #[pyclass(name = $rec_name)]
        #[derive(Clone)]
        pub struct $py_rec {
            id: u8,
            tag: u8,
            hits: $hit_container,
            errors: Vec<EventError>,
        }

        #[pymethods]
        impl $py_rec {
            #[new]
            fn new() -> Self {
                Self { id: 0, tag: 0, hits: <$hit_container>::default(), errors: Vec::new() }
            }
            #[getter]
            fn id(&self) -> u8 {
                self.id
            }
            #[setter]
            fn set_id(&mut self, v: u8) {
                self.id = v;
            }
            #[getter]
            fn tag(&self) -> u8 {
                self.tag
            }
            #[setter]
            fn set_tag(&mut self, v: u8) {
                self.tag = v;
            }
            #[getter]
            fn hits(&self) -> $py_hit_wrap {
                $py_hit_wrap { inner: self.hits.clone() }
            }
            #[setter]
            fn set_hits(&mut self, v: &$py_hit_wrap) {
                self.hits = v.inner.clone();
            }
            #[getter]
            fn errors(&self) -> Vec<PyEventError> {
                self.errors.iter().map(|&e| PyEventError { inner: e }).collect()
            }
            #[setter]
            fn set_errors(&mut self, v: Vec<PyEventError>) {
                self.errors = v.into_iter().map(|e| e.inner).collect();
            }
        }

        impl $py_rec {
            fn from_record(r: &EventRecord<$hit_container>) -> Self {
                Self { id: r.id, tag: r.tag, hits: r.hits.clone(), errors: r.errors.clone() }
            }
        }

        #[pyclass(name = $drain_name)]
        #[derive(Clone)]
        pub struct $py_drain {
            records: Vec<$py_rec>,
            orphan_errors: Vec<EventError>,
            dropped_count: usize,
        }

        #[pymethods]
        impl $py_drain {
            #[getter]
            fn records(&self) -> Vec<$py_rec> {
                self.records.clone()
            }
            #[setter]
            fn set_records(&mut self, v: Vec<$py_rec>) {
                self.records = v;
            }
            #[getter]
            fn orphan_errors(&self) -> Vec<PyEventError> {
                self.orphan_errors.iter().map(|&e| PyEventError { inner: e }).collect()
            }
            #[setter]
            fn set_orphan_errors(&mut self, v: Vec<PyEventError>) {
                self.orphan_errors = v.into_iter().map(|e| e.inner).collect();
            }
            #[getter]
            fn dropped_count(&self) -> usize {
                self.dropped_count
            }
            #[setter]
            fn set_dropped_count(&mut self, v: usize) {
                self.dropped_count = v;
            }
        }

        #[pyclass(name = $cb_name, unsendable)]
        pub struct $py_cb {
            inner: Rc<RefCell<$rs_cb>>,
        }

        #[pymethods]
        impl $py_cb {
            #[new]
            #[pyo3(signature = (max_pending_records = <$rs_cb>::DEFAULT_MAX_PENDING_RECORDS))]
            fn new(max_pending_records: usize) -> Self {
                Self { inner: Rc::new(RefCell::new(<$rs_cb>::with_capacity(max_pending_records))) }
            }
            fn clear(&mut self) {
                self.inner.borrow_mut().clear();
            }
            fn reserve(&mut self, num_events: usize) {
                self.inner.borrow_mut().reserve(num_events);
            }
            fn take_records(&mut self) -> Vec<$py_rec> {
                self.inner
                    .borrow_mut()
                    .take_records()
                    .iter()
                    .map(<$py_rec>::from_record)
                    .collect()
            }
            fn take_orphan_errors(&mut self) -> Vec<PyEventError> {
                self.inner
                    .borrow_mut()
                    .take_orphan_errors()
                    .into_iter()
                    .map(|e| PyEventError { inner: e })
                    .collect()
            }
            fn take_dropped_count(&mut self) -> usize {
                self.inner.borrow_mut().take_dropped_count()
            }
            fn has_decode_errors(&self) -> bool {
                self.inner.borrow().has_decode_errors()
            }
            fn dropped_count(&self) -> usize {
                self.inner.borrow().dropped_count()
            }
            fn max_pending_records(&self) -> usize {
                self.inner.borrow().max_pending_records()
            }
            #[pyo3(signature = (opt, chip_type = ChipType::RD53C))]
            fn make_decoder(&self, opt: &PyOptions, chip_type: ChipType) -> PyDecCore {
                PyDecCore {
                    engine: DecEngine::new(DataFormat {
                        chip_type: chip_type.into(),
                        options: opt.inner,
                    }),
                    debug: DebugEventVoid,
                    cb: SharedCallback::$shared(Rc::clone(&self.inner)),
                }
            }
            #[getter]
            fn records(&self) -> Vec<$py_rec> {
                self.inner.borrow().records().iter().map(<$py_rec>::from_record).collect()
            }
            #[getter]
            fn orphan_errors(&self) -> Vec<PyEventError> {
                self.inner
                    .borrow()
                    .orphan_errors()
                    .iter()
                    .map(|&e| PyEventError { inner: e })
                    .collect()
            }
            /// Drain records, orphan errors, and dropped count together.
            fn take_all(&mut self) -> $py_drain {
                let drain = self.inner.borrow_mut().take_all();
                $py_drain {
                    records: drain.records.iter().map(<$py_rec>::from_record).collect(),
                    orphan_errors: drain.orphan_errors,
                    dropped_count: drain.dropped_count,
                }
            }
            fn evt_init(&mut self, tag: u8) {
                self.inner.borrow_mut().evt_init(tag);
            }
            fn evt_next(&mut self, tag: u8) {
                self.inner.borrow_mut().evt_next(tag);
            }
            fn evt_done(&mut self) {
                self.inner.borrow_mut().evt_done();
            }
            fn add_hit(&mut self, col: u16, row: u16, tot: u16) {
                self.inner.borrow_mut().add_hit(col, row, tot);
            }
            fn add_hmap(&mut self, qcol: u8, qrow: u8, hmap: u16, tots: u64) {
                self.inner.borrow_mut().add_hmap(qcol, qrow, hmap, tots);
            }
            fn add_qcore(&mut self, qcol: u8, qrow: u8, qtot: u64) {
                self.inner.borrow_mut().add_qcore(qcol, qrow, qtot);
            }
            fn on_error(&mut self, error: &PyEventError) -> u8 {
                self.inner.borrow_mut().on_error(error.inner, None).to_code()
            }
        }
    };
}

record_callback!(
    PyHitVecRecordCallback,
    PyHitVecRecord,
    PyHitVecDrainResult,
    "HitVecRecord",
    "HitVecDrainResult",
    "HitVecRecordCallback",
    HitVecRecordCallback,
    itksw_ds::HitVec,
    PyHitVec,
    HitVec
);
record_callback!(
    PyHitMapRecordCallback,
    PyHitMapRecord,
    PyHitMapDrainResult,
    "HitMapRecord",
    "HitMapDrainResult",
    "HitMapRecordCallback",
    HitMapRecordCallback,
    itksw_ds::HitMap,
    PyHitMap,
    HitMap
);

/// Strategy requested by an error callback. Rust port of `intf::ErrorRecoveryStrategy`.
#[pyclass(name = "ErrorRecoveryStrategy", eq, eq_int)]
#[derive(Clone, Copy, PartialEq, Eq)]
pub enum PyErrorRecoveryStrategy {
    /// Continue decoding.
    ContinueDecoding = 0,
    /// Drop the rest of the event.
    DropEvent = 1,
}

/// Integer value of an `OutputErrorCode` (`output_error_code_to_int`).
#[pyfunction]
fn output_error_code_to_int(code: PyOutputErrorCode) -> usize {
    OutputErrorCode::from(code).as_usize()
}

/// Integer value of an `EventErrorCode` (`event_error_code_to_int`).
#[pyfunction]
fn event_error_code_to_int(code: PyEventErrorCode) -> usize {
    EventErrorCode::from(code).as_usize()
}

/// Register everything into the `_endec` module.
pub fn register(m: &Bound<'_, PyModule>) -> PyResult<()> {
    m.add_class::<PyOptions>()?;
    m.add_class::<PyDataFormat>()?;
    m.add_class::<PyEncoderOptions>()?;
    m.add_class::<PyOutputErrorCode>()?;
    m.add_class::<PyOutputError>()?;
    m.add_class::<PyEventErrorCode>()?;
    m.add_class::<PyEventError>()?;
    m.add_class::<PyDecCore>()?;
    m.add_class::<PyEncoder>()?;
    m.add_class::<PyBitFlipper>()?;
    m.add_class::<PyHistogramCallback>()?;
    m.add_class::<PyHitVecRecord>()?;
    m.add_class::<PyHitVecDrainResult>()?;
    m.add_class::<PyHitVecRecordCallback>()?;
    m.add_class::<PyHitMapRecord>()?;
    m.add_class::<PyHitMapDrainResult>()?;
    m.add_class::<PyHitMapRecordCallback>()?;
    m.add_class::<PyErrorRecoveryStrategy>()?;
    m.add_function(wrap_pyfunction!(output_error_code_to_int, m)?)?;
    m.add_function(wrap_pyfunction!(event_error_code_to_int, m)?)?;
    m.add("OUTPUT_ERROR_COUNT", OUTPUT_ERROR_COUNT)?;
    m.add("EVENT_ERROR_COUNT", EVENT_ERROR_COUNT)?;
    Ok(())
}
