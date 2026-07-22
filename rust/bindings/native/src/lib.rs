//! Combined native extension module `_itksw_native`.
//!
//! PyO3 gives each compiled extension its own Python type objects, so splitting the classes
//! across three separate `.so`s would make e.g. an `_endec` `HitMap` a different type from an
//! `_ds` `HitMap` (breaking `==` and argument passing). Building one module with three
//! submodules keeps a single shared type registry while preserving the
//! `itksw.pix.{defs,ds,endec}` import layout: the submodules are registered in `sys.modules`
//! under the dotted names the package `__init__.py` files import from
//! (`itksw.pix.defs._defs`, `itksw.pix.ds._ds`, `itksw.pix.endec._endec`).

use pyo3::prelude::*;
use pyo3::types::PyDict;

#[pymodule]
fn _itksw_native(py: Python<'_>, m: &Bound<'_, PyModule>) -> PyResult<()> {
    let defs = PyModule::new_bound(py, "_defs")?;
    itksw_py_common::defs::register(&defs)?;

    let ds = PyModule::new_bound(py, "_ds")?;
    itksw_py_common::ds::register(&ds)?;

    let endec = PyModule::new_bound(py, "_endec")?;
    itksw_py_common::endec::register(&endec)?;

    // Expose as attributes of the parent module...
    m.add_submodule(&defs)?;
    m.add_submodule(&ds)?;
    m.add_submodule(&endec)?;

    // ...and register under the dotted names the package `__init__.py`s import from, so
    // `from ._defs import *` (etc.) resolves to these shared submodules.
    let sys_modules: Bound<'_, PyDict> = py
        .import_bound("sys")?
        .getattr("modules")?
        .downcast_into()?;
    sys_modules.set_item("itksw.pix.defs._defs", &defs)?;
    sys_modules.set_item("itksw.pix.ds._ds", &ds)?;
    sys_modules.set_item("itksw.pix.endec._endec", &endec)?;

    Ok(())
}
