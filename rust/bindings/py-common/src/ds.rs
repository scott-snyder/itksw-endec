//! `_ds` module contents (Hit, HitMap, HitVec, histograms, generators).
//!
//! Note on numpy arrays: the C++ exposes zero-copy views into the histogram buffer. Here the
//! `values`/`array` properties return numpy arrays copied from the buffer. Reads are
//! identical; unlike the C++ they do not write through. This is the one intentional
//! behavioural deviation from the nanobind surface.

use itksw_ds::{
    ChipHistograms, FixedOccHitGen, FixedProbHitGen, Histogram, HistogramStatsChannels, Hit,
    HitContainer, HitGen, HitMap, HitVec, PixelHistogramLayout, PixelHistogramValueType,
    PixelStorageMode, TotStatsLayout,
};
use numpy::{PyArray1, PyArray3, PyArrayMethods};
use pyo3::prelude::*;

/// Convert a Python sequence of hit-likes into `Vec<Hit>`. Each element may be a `Hit`, or any
/// 3-element sequence `(col, row, tot)` (tuple or list), matching the C++ nanobind casts.
fn extract_hits(seq: &Bound<'_, PyAny>) -> PyResult<Vec<Hit>> {
    let mut hits = Vec::new();
    for item in seq.iter()? {
        let item = item?;
        if let Ok(hit) = item.extract::<PyRef<'_, PyHit>>() {
            hits.push(hit.inner);
        } else if let Ok((col, row, tot)) = item.extract::<(u16, u16, u16)>() {
            hits.push(Hit::new(col, row, tot));
        } else {
            // Accept a 3-element list `[col, row, tot]` as well as a tuple.
            let v: Vec<u16> = item.extract()?;
            if v.len() != 3 {
                return Err(pyo3::exceptions::PyValueError::new_err(
                    "hit must have exactly 3 elements (col, row, tot)",
                ));
            }
            hits.push(Hit::new(v[0], v[1], v[2]));
        }
    }
    Ok(hits)
}

#[pyclass(name = "Hit")]
#[derive(Clone)]
pub struct PyHit {
    pub inner: Hit,
}

#[pymethods]
impl PyHit {
    #[new]
    #[pyo3(signature = (col = None, row = 0, tot = 0))]
    fn new(col: Option<Bound<'_, PyAny>>, row: u16, tot: u16) -> PyResult<Self> {
        match col {
            None => Ok(Self { inner: Hit::new(0, 0, 0) }),
            Some(arg) => {
                // Copy constructor: `Hit(other_hit)`.
                if let Ok(other) = arg.extract::<PyRef<'_, PyHit>>() {
                    return Ok(other.clone());
                }
                let col = arg.extract::<u16>()?;
                Ok(Self { inner: Hit::new(col, row, tot) })
            }
        }
    }
    #[staticmethod]
    fn copy(hit: &PyHit) -> Self {
        hit.clone()
    }
    fn clear(&mut self) {
        self.inner.clear();
    }
    fn get_col(&self) -> u16 {
        self.inner.get_col()
    }
    fn get_row(&self) -> u16 {
        self.inner.get_row()
    }
    fn get_tot(&self) -> u16 {
        self.inner.get_tot()
    }
    fn set_col(&mut self, col: u16) {
        self.inner.set_col(col);
    }
    fn set_row(&mut self, row: u16) {
        self.inner.set_row(row);
    }
    fn set_tot(&mut self, tot: u16) {
        self.inner.set_tot(tot);
    }
    #[getter(col)]
    fn col_prop(&self) -> u16 {
        self.inner.col
    }
    #[setter(col)]
    fn col_set(&mut self, v: u16) {
        self.inner.col = v;
    }
    #[getter(row)]
    fn row_prop(&self) -> u16 {
        self.inner.row
    }
    #[setter(row)]
    fn row_set(&mut self, v: u16) {
        self.inner.row = v;
    }
    #[getter(tot)]
    fn tot_prop(&self) -> u16 {
        self.inner.tot
    }
    #[setter(tot)]
    fn tot_set(&mut self, v: u16) {
        self.inner.tot = v;
    }
}

fn hits_to_pylist<T: HitContainer>(py: Python<'_>, c: &T) -> Py<PyAny> {
    let list = pyo3::types::PyList::empty_bound(py);
    c.iterate_hits(&mut |h| {
        let item = pyo3::types::PyList::new_bound(py, [h.col, h.row, h.tot]);
        list.append(item).unwrap();
    });
    list.into_any().unbind()
}

#[pyclass(name = "HitMap")]
#[derive(Clone)]
pub struct PyHitMap {
    pub inner: HitMap,
}

#[pymethods]
impl PyHitMap {
    #[new]
    #[pyo3(signature = (source = None))]
    fn new(source: Option<Bound<'_, PyAny>>) -> PyResult<Self> {
        let Some(arg) = source else {
            return Ok(Self { inner: HitMap::new() });
        };
        if let Ok(hm) = arg.extract::<PyRef<'_, PyHitMap>>() {
            return Ok(hm.clone());
        }
        if let Ok(hv) = arg.extract::<PyRef<'_, PyHitVec>>() {
            return Ok(Self { inner: HitMap::from(&hv.inner) });
        }
        let hits = extract_hits(&arg).map_err(|_| {
            pyo3::exceptions::PyTypeError::new_err(
                "HitMap expects nothing, a list of (col,row,tot) hits, a HitVec, or a HitMap",
            )
        })?;
        Ok(Self { inner: HitMap::from_hits(&hits) })
    }
    #[staticmethod]
    fn from_tuples(hits: Vec<(u16, u16, u16)>) -> Self {
        let hv: Vec<Hit> = hits.into_iter().map(|(c, r, t)| Hit::new(c, r, t)).collect();
        Self { inner: HitMap::from_hits(&hv) }
    }
    #[staticmethod]
    fn from_hitvec(hits: &PyHitVec) -> Self {
        Self { inner: HitMap::from(&hits.inner) }
    }
    #[staticmethod]
    fn copy(hits: &PyHitMap) -> Self {
        hits.clone()
    }
    fn __getitem__(&self, index: (u16, u16)) -> u16 {
        self.inner.get_hit(index.0, index.1)
    }
    fn __setitem__(&mut self, index: (u16, u16), value: u16) {
        self.inner.tots.set(index.0, index.1, value);
    }
    fn __repr__(&self) -> String {
        self.inner.to_string()
    }
    fn __eq__(&self, other: &PyHitMap) -> bool {
        self.inner == other.inner
    }
    fn __ne__(&self, other: &PyHitMap) -> bool {
        self.inner != other.inner
    }
    #[pyo3(signature = (col, row = 0, tot = 0))]
    fn set_hit(&mut self, col: Bound<'_, PyAny>, row: u16, tot: u16) -> PyResult<()> {
        if let Ok(hit) = col.extract::<PyRef<'_, PyHit>>() {
            self.inner.set_hit_obj(hit.inner);
            return Ok(());
        }
        let col = col.extract::<u16>()?;
        self.inner.set_hit(col, row, tot);
        Ok(())
    }
    fn get_hit(&self, col: u16, row: u16) -> u16 {
        self.inner.get_hit(col, row)
    }
    fn iterate_hits(&self, fn_: Bound<'_, PyAny>) -> PyResult<()> {
        let mut err: Option<PyErr> = None;
        self.inner.iterate_hits(&mut |h| {
            if err.is_none() {
                if let Err(e) = fn_.call1((PyHit { inner: h },)) {
                    err = Some(e);
                }
            }
        });
        err.map_or(Ok(()), Err)
    }
    fn to_list(&self, py: Python<'_>) -> Py<PyAny> {
        hits_to_pylist(py, &self.inner)
    }
    fn count_hits(&self) -> i32 {
        self.inner.count_hits()
    }
    fn occupancy(&self) -> f64 {
        self.inner.occupancy()
    }
    fn clear(&mut self) {
        self.inner.clear();
    }
    fn to_string(&self) -> String {
        self.inner.to_string()
    }
}

#[pyclass(name = "HitVec")]
#[derive(Clone)]
pub struct PyHitVec {
    pub inner: HitVec,
}

#[pymethods]
impl PyHitVec {
    #[new]
    #[pyo3(signature = (source = None))]
    fn new(source: Option<Bound<'_, PyAny>>) -> PyResult<Self> {
        let Some(arg) = source else {
            return Ok(Self { inner: HitVec::new() });
        };
        if let Ok(hv) = arg.extract::<PyRef<'_, PyHitVec>>() {
            return Ok(hv.clone());
        }
        if let Ok(hm) = arg.extract::<PyRef<'_, PyHitMap>>() {
            return Ok(Self { inner: HitVec::from(&hm.inner) });
        }
        let hits = extract_hits(&arg).map_err(|_| {
            pyo3::exceptions::PyTypeError::new_err(
                "HitVec expects nothing, a list of (col,row,tot) hits, a HitMap, or a HitVec",
            )
        })?;
        Ok(Self { inner: HitVec::from_hits(&hits) })
    }
    #[staticmethod]
    fn from_tuples(hits: Vec<(u16, u16, u16)>) -> Self {
        let hv: Vec<Hit> = hits.into_iter().map(|(c, r, t)| Hit::new(c, r, t)).collect();
        Self { inner: HitVec::from_hits(&hv) }
    }
    #[staticmethod]
    fn from_hitmap(hits: &PyHitMap) -> Self {
        Self { inner: HitVec::from(&hits.inner) }
    }
    #[staticmethod]
    fn copy(hits: &PyHitVec) -> Self {
        hits.clone()
    }
    fn __getitem__(&self, index: (u16, u16)) -> u16 {
        self.inner.get_hit(index.0, index.1)
    }
    fn __setitem__(&mut self, index: (u16, u16), value: u16) {
        self.inner.set_hit(index.0, index.1, value);
    }
    fn __repr__(&self) -> String {
        self.inner.to_string()
    }
    fn __eq__(&self, other: &PyHitVec) -> bool {
        self.inner == other.inner
    }
    fn __ne__(&self, other: &PyHitVec) -> bool {
        self.inner != other.inner
    }
    #[pyo3(signature = (col, row = 0, tot = 0))]
    fn set_hit(&mut self, col: Bound<'_, PyAny>, row: u16, tot: u16) -> PyResult<()> {
        if let Ok(hit) = col.extract::<PyRef<'_, PyHit>>() {
            self.inner.set_hit_obj(hit.inner);
            return Ok(());
        }
        let col = col.extract::<u16>()?;
        self.inner.set_hit(col, row, tot);
        Ok(())
    }
    fn get_hit(&self, col: u16, row: u16) -> u16 {
        self.inner.get_hit(col, row)
    }
    fn iterate_hits(&self, fn_: Bound<'_, PyAny>) -> PyResult<()> {
        let mut err: Option<PyErr> = None;
        self.inner.iterate_hits(&mut |h| {
            if err.is_none() {
                if let Err(e) = fn_.call1((PyHit { inner: h },)) {
                    err = Some(e);
                }
            }
        });
        err.map_or(Ok(()), Err)
    }
    fn to_list(&self, py: Python<'_>) -> Py<PyAny> {
        hits_to_pylist(py, &self.inner)
    }
    fn count_hits(&self) -> i32 {
        self.inner.count_hits()
    }
    fn occupancy(&self) -> f64 {
        self.inner.occupancy()
    }
    fn clear(&mut self) {
        self.inner.clear();
    }
    fn to_string(&self) -> String {
        self.inner.to_string()
    }
}

#[pyclass(name = "PixelStorageMode", eq, eq_int)]
#[derive(Clone, Copy, PartialEq, Eq)]
pub enum PyPixelStorageMode {
    HIT_COUNT,
    HIT_COUNT_AND_STATS,
    FULL,
}

impl From<PyPixelStorageMode> for PixelStorageMode {
    fn from(m: PyPixelStorageMode) -> Self {
        match m {
            PyPixelStorageMode::HIT_COUNT => PixelStorageMode::HitCount,
            PyPixelStorageMode::HIT_COUNT_AND_STATS => PixelStorageMode::HitCountAndStats,
            PyPixelStorageMode::FULL => PixelStorageMode::Full,
        }
    }
}

#[pyclass(name = "PixelHistogramValueType", eq, eq_int)]
#[derive(Clone, Copy, PartialEq, Eq)]
pub enum PyPixelHistogramValueType {
    HIT_COUNT,
    TOT_SUM,
    TOTSQ_SUM,
    TOT_DIST_BASE,
    TOT_DIST,
}

impl From<PixelHistogramValueType> for PyPixelHistogramValueType {
    fn from(v: PixelHistogramValueType) -> Self {
        match v {
            PixelHistogramValueType::HitCount => Self::HIT_COUNT,
            PixelHistogramValueType::TotSum => Self::TOT_SUM,
            PixelHistogramValueType::TotsqSum => Self::TOTSQ_SUM,
            PixelHistogramValueType::TotDistBase => Self::TOT_DIST_BASE,
            PixelHistogramValueType::Empty | PixelHistogramValueType::TotDist => Self::TOT_DIST,
        }
    }
}

#[pyclass(name = "HistogramStatsChannels")]
#[derive(Clone)]
pub struct PyHistogramStatsChannels {
    pub inner: HistogramStatsChannels,
}

#[pymethods]
impl PyHistogramStatsChannels {
    #[new]
    #[pyo3(signature = (count = 0, sum = 0, sum2 = 0))]
    fn new(count: usize, sum: usize, sum2: usize) -> Self {
        Self { inner: HistogramStatsChannels { count, sum, sum2 } }
    }
    #[getter]
    fn count(&self) -> usize {
        self.inner.count
    }
    #[setter]
    fn set_count(&mut self, v: usize) {
        self.inner.count = v;
    }
    #[getter]
    fn sum(&self) -> usize {
        self.inner.sum
    }
    #[setter]
    fn set_sum(&mut self, v: usize) {
        self.inner.sum = v;
    }
    #[getter]
    fn sum2(&self) -> usize {
        self.inner.sum2
    }
    #[setter]
    fn set_sum2(&mut self, v: usize) {
        self.inner.sum2 = v;
    }
}

#[pyclass(name = "Histogram")]
#[derive(Clone)]
pub struct PyHistogram {
    pub inner: Histogram,
}

fn flat_values<'py>(py: Python<'py>, h: &Histogram) -> Bound<'py, PyArray1<u32>> {
    PyArray1::from_slice_bound(py, h.values())
}

fn shaped_values<'py>(py: Python<'py>, h: &Histogram) -> Bound<'py, PyArray3<u32>> {
    let arr = PyArray3::<u32>::zeros_bound(py, [h.rows(), h.columns(), h.channels()], false);
    {
        let mut view = unsafe { arr.as_array_mut() };
        for row in 0..h.rows() {
            for col in 0..h.columns() {
                for ch in 0..h.channels() {
                    view[[row, col, ch]] = h.get(ch, col, row);
                }
            }
        }
    }
    arr
}

#[pymethods]
impl PyHistogram {
    #[new]
    #[pyo3(signature = (channels, columns = 1, rows = 1, init = 0))]
    fn new(channels: usize, columns: usize, rows: usize, init: u32) -> Self {
        Self { inner: Histogram::new(channels, columns, rows, init) }
    }
    fn columns(&self) -> usize {
        self.inner.columns()
    }
    fn rows(&self) -> usize {
        self.inner.rows()
    }
    fn channels(&self) -> usize {
        self.inner.channels()
    }
    fn size(&self) -> usize {
        self.inner.size()
    }
    fn empty(&self) -> bool {
        self.inner.is_empty()
    }
    #[getter]
    fn shape(&self) -> (usize, usize, usize) {
        (self.inner.rows(), self.inner.columns(), self.inner.channels())
    }
    #[getter]
    fn ndim(&self) -> i32 {
        3
    }
    #[getter]
    fn dtype(&self) -> &'static str {
        "uint32"
    }
    fn clear(&mut self) {
        self.inner.clear();
    }
    fn __eq__(&self, other: &PyHistogram) -> bool {
        self.inner == other.inner
    }
    fn same_dimensions(&self, other: &PyHistogram) -> bool {
        self.inner.same_dimensions(&other.inner)
    }
    fn merge(&mut self, other: &PyHistogram) -> bool {
        self.inner.merge(&other.inner)
    }
    fn fill(&mut self, value: u32) {
        self.inner.fill(value);
    }
    #[pyo3(signature = (channels, columns = 1, rows = 1, init = 0))]
    fn resize(&mut self, channels: usize, columns: usize, rows: usize, init: u32) {
        self.inner.resize(channels, columns, rows, init);
    }
    #[pyo3(signature = (channel, column, row = 0, delta = 1))]
    fn increment(&mut self, channel: usize, column: usize, row: usize, delta: u32) {
        self.inner.increment(channel, column, row, delta);
    }
    fn __getitem__(&self, index: (usize, usize, usize)) -> u32 {
        self.inner.get(index.0, index.1, index.2)
    }
    fn __setitem__(&mut self, index: (usize, usize, usize), value: u32) {
        self.inner.set(index.0, index.1, index.2, value);
    }
    #[pyo3(signature = (stats, column = 0, row = 0))]
    fn get_count(&self, stats: &PyHistogramStatsChannels, column: usize, row: usize) -> u32 {
        self.inner.get_count(stats.inner, column, row)
    }
    #[pyo3(signature = (stats, column = 0, row = 0))]
    fn get_mean(&self, stats: &PyHistogramStatsChannels, column: usize, row: usize) -> f64 {
        self.inner.get_mean(stats.inner, column, row)
    }
    #[pyo3(signature = (stats, column = 0, row = 0))]
    fn get_variance(&self, stats: &PyHistogramStatsChannels, column: usize, row: usize) -> f64 {
        self.inner.get_variance(stats.inner, column, row)
    }
    #[pyo3(signature = (stats, column = 0, row = 0))]
    fn get_stddev(&self, stats: &PyHistogramStatsChannels, column: usize, row: usize) -> f64 {
        self.inner.get_stddev(stats.inner, column, row)
    }
    #[getter]
    fn values<'py>(&self, py: Python<'py>) -> Bound<'py, PyArray1<u32>> {
        flat_values(py, &self.inner)
    }
    #[getter]
    fn array<'py>(&self, py: Python<'py>) -> Bound<'py, PyArray3<u32>> {
        shaped_values(py, &self.inner)
    }
}

#[pyclass(name = "PixelHistogramLayout")]
pub struct PyPixelHistogramLayout {
    pub inner: PixelHistogramLayout,
}

#[pymethods]
impl PyPixelHistogramLayout {
    #[new]
    #[pyo3(signature = (mode = PyPixelStorageMode::FULL))]
    fn new(mode: PyPixelStorageMode) -> Self {
        Self { inner: PixelHistogramLayout::new(mode.into()) }
    }
    fn mode(&self) -> PyPixelStorageMode {
        match self.inner.mode() {
            PixelStorageMode::HitCount => PyPixelStorageMode::HIT_COUNT,
            PixelStorageMode::HitCountAndStats => PyPixelStorageMode::HIT_COUNT_AND_STATS,
            PixelStorageMode::Full => PyPixelStorageMode::FULL,
        }
    }
    fn has_hit_count(&self) -> bool {
        self.inner.has_hit_count()
    }
    fn has_tot_stats(&self) -> bool {
        self.inner.has_tot_stats()
    }
    fn has_tot_dist(&self) -> bool {
        self.inner.has_tot_dist()
    }
    fn channel_count(&self) -> usize {
        self.inner.channel_count()
    }
    fn hit_count_channel(&self) -> usize {
        self.inner.hit_count_channel()
    }
    fn tot_sum_channel(&self) -> usize {
        self.inner.tot_sum_channel()
    }
    fn totsq_sum_channel(&self) -> usize {
        self.inner.totsq_sum_channel()
    }
    fn tot_dist_base_channel(&self) -> usize {
        self.inner.tot_dist_base_channel()
    }
    fn tot_dist_channel(&self, tot: usize) -> usize {
        self.inner.tot_dist_channel(tot)
    }
    fn value_type(&self, channel: usize) -> PyPixelHistogramValueType {
        self.inner.value_type(channel).into()
    }
    #[classattr]
    fn tot_dist_channels() -> usize {
        PixelHistogramLayout::TOT_DIST_CHANNELS
    }
}

#[pyclass(name = "TotStatsLayout")]
pub struct PyTotStatsLayout;

#[pymethods]
impl PyTotStatsLayout {
    #[classattr]
    fn count_channel() -> usize {
        TotStatsLayout::COUNT_CHANNEL
    }
    #[classattr]
    fn sum_channel() -> usize {
        TotStatsLayout::SUM_CHANNEL
    }
    #[classattr]
    fn sum2_channel() -> usize {
        TotStatsLayout::SUMSQ_CHANNEL
    }
    #[classattr]
    fn channel_count() -> usize {
        TotStatsLayout::CHANNEL_COUNT
    }
    #[classattr]
    fn stats_channels() -> PyHistogramStatsChannels {
        PyHistogramStatsChannels { inner: TotStatsLayout::STATS_CHANNELS }
    }
}

#[pyclass(name = "ChipHistograms")]
pub struct PyChipHistograms {
    pub inner: ChipHistograms,
}

#[pymethods]
impl PyChipHistograms {
    #[new]
    #[pyo3(signature = (pixel_mode = PyPixelStorageMode::FULL))]
    fn new(pixel_mode: PyPixelStorageMode) -> Self {
        Self { inner: ChipHistograms::new(pixel_mode.into()) }
    }
    fn reset(&mut self) {
        self.inner.reset();
    }
    fn record_event(&mut self, tag: u8) {
        self.inner.record_event(tag);
    }
    fn record_hit(&mut self, col: u16, row: u16, tot: u16) {
        self.inner.record_hit(col, row, tot);
    }
    #[pyo3(signature = (error_code, qcol = 0, qrow = 0))]
    fn record_error(&mut self, error_code: usize, qcol: usize, qrow: usize) {
        self.inner.record_error(error_code, qcol, qrow);
    }
    fn has_pixel_tot_stats(&self) -> bool {
        self.inner.has_pixel_tot_stats()
    }
    fn has_pixel_tot_dist(&self) -> bool {
        self.inner.has_pixel_tot_dist()
    }
    fn pixel_tot_mean(&self, col: u16, row: u16) -> f64 {
        self.inner.pixel_tot_mean(col, row)
    }
    fn pixel_tot_variance(&self, col: u16, row: u16) -> f64 {
        self.inner.pixel_tot_variance(col, row)
    }
    fn pixel_tot_stddev(&self, col: u16, row: u16) -> f64 {
        self.inner.pixel_tot_stddev(col, row)
    }
    fn pixel_hit_count(&self, col: u16, row: u16) -> u32 {
        self.inner.pixel_hit_count(col, row)
    }
    fn global_tot_mean(&self) -> f64 {
        self.inner.global_tot_mean()
    }
    fn global_tot_variance(&self) -> f64 {
        self.inner.global_tot_variance()
    }
    fn global_tot_stddev(&self) -> f64 {
        self.inner.global_tot_stddev()
    }
    fn global_hit_count(&self) -> u32 {
        self.inner.global_hit_count()
    }
    #[getter]
    fn num_events(&self) -> u32 {
        self.inner.num_events
    }
    #[setter]
    fn set_num_events(&mut self, v: u32) {
        self.inner.num_events = v;
    }
    #[getter]
    fn cur_tag(&self) -> u8 {
        self.inner.cur_tag
    }
    #[setter]
    fn set_cur_tag(&mut self, v: u8) {
        self.inner.cur_tag = v;
    }
    #[getter]
    fn uuid(&self) -> u64 {
        self.inner.uuid
    }
    #[setter]
    fn set_uuid(&mut self, v: u64) {
        self.inner.uuid = v;
    }
    #[getter]
    fn pixel_layout(&self) -> PyPixelHistogramLayout {
        PyPixelHistogramLayout { inner: self.inner.pixel_layout }
    }
    #[getter]
    fn pixel_hists(&self) -> PyHistogram {
        PyHistogram { inner: self.inner.pixel_hists.clone() }
    }
    #[getter]
    fn global_tot_stats(&self) -> PyHistogram {
        PyHistogram { inner: self.inner.global_tot_stats.clone() }
    }
    #[getter]
    fn tot_dist(&self) -> PyHistogram {
        PyHistogram { inner: self.inner.tot_dist.clone() }
    }
    #[getter]
    fn tag_dist(&self) -> PyHistogram {
        PyHistogram { inner: self.inner.tag_dist.clone() }
    }
    #[getter]
    fn error_dist(&self) -> PyHistogram {
        PyHistogram { inner: self.inner.error_dist.clone() }
    }
    #[getter]
    fn error_per_basetag_dist(&self) -> PyHistogram {
        PyHistogram { inner: self.inner.error_per_basetag_dist.clone() }
    }
    #[getter]
    fn pixel_hists_values<'py>(&self, py: Python<'py>) -> Bound<'py, PyArray1<u32>> {
        flat_values(py, &self.inner.pixel_hists)
    }
    #[getter]
    fn pixel_hists_array<'py>(&self, py: Python<'py>) -> Bound<'py, PyArray3<u32>> {
        shaped_values(py, &self.inner.pixel_hists)
    }
}

#[pyclass(name = "FixedOccHitGen")]
pub struct PyFixedOccHitGen {
    pub inner: FixedOccHitGen,
}

#[pymethods]
impl PyFixedOccHitGen {
    #[new]
    fn new(seed: u32, occupancy: i32) -> Self {
        Self { inner: FixedOccHitGen::new(seed, occupancy) }
    }
    fn reset(&mut self) {
        self.inner.reset();
    }
    fn gen_next(&mut self, target: Bound<'_, PyAny>) -> PyResult<bool> {
        gen_next_dispatch(&mut self.inner, target)
    }
    fn apply(&mut self, target: Bound<'_, PyAny>) -> PyResult<bool> {
        gen_next_dispatch(&mut self.inner, target)
    }
}

#[pyclass(name = "FixedProbHitGen")]
pub struct PyFixedProbHitGen {
    pub inner: FixedProbHitGen,
}

#[pymethods]
impl PyFixedProbHitGen {
    #[new]
    fn new(seed: u32, occupancy: f32) -> Self {
        Self { inner: FixedProbHitGen::new(seed, occupancy) }
    }
    fn reset(&mut self) {
        self.inner.reset();
    }
    fn gen_next(&mut self, target: Bound<'_, PyAny>) -> PyResult<bool> {
        gen_next_dispatch(&mut self.inner, target)
    }
    fn apply(&mut self, target: Bound<'_, PyAny>) -> PyResult<bool> {
        gen_next_dispatch(&mut self.inner, target)
    }
}

/// Dispatch a generator over either a `HitMap` or a `HitVec` argument.
fn gen_next_dispatch<G: HitGen>(gen: &mut G, target: Bound<'_, PyAny>) -> PyResult<bool> {
    if let Ok(mut m) = target.extract::<PyRefMut<'_, PyHitMap>>() {
        return Ok(gen.apply_map(&mut m.inner));
    }
    if let Ok(mut v) = target.extract::<PyRefMut<'_, PyHitVec>>() {
        return Ok(gen.apply_vec(&mut v.inner));
    }
    Err(pyo3::exceptions::PyTypeError::new_err(
        "gen_next expects a HitMap or HitVec",
    ))
}

/// Register everything into the `_ds` module.
pub fn register(m: &Bound<'_, PyModule>) -> PyResult<()> {
    m.add_class::<PyHit>()?;
    m.add_class::<PyHitMap>()?;
    m.add_class::<PyHitVec>()?;
    m.add_class::<PyPixelStorageMode>()?;
    m.add_class::<PyPixelHistogramValueType>()?;
    m.add_class::<PyHistogramStatsChannels>()?;
    m.add_class::<PyHistogram>()?;
    m.add_class::<PyPixelHistogramLayout>()?;
    m.add_class::<PyTotStatsLayout>()?;
    m.add_class::<PyChipHistograms>()?;
    m.add_class::<PyFixedOccHitGen>()?;
    m.add_class::<PyFixedProbHitGen>()?;
    m.add("HIT_COUNT", PyPixelStorageMode::HIT_COUNT)?;
    m.add("HIT_COUNT_AND_STATS", PyPixelStorageMode::HIT_COUNT_AND_STATS)?;
    m.add("FULL", PyPixelStorageMode::FULL)?;
    Ok(())
}
