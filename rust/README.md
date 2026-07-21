# endec — Rust implementation

A Rust port of the ITkPix encoder/decoder (`itksw::pix::{defs,ds,endec}`) plus Python
bindings, mirroring the C++ library in `../itksw` and the nanobind modules in `../src`.

## Layout

```
rust/
  crates/
    itksw-defs/    # chip geometry, bit utils, chip/coord helpers  (itksw::pix::defs)
    itksw-ds/      # Hit, HitMap, HitVec, QCoreHit, Histogram, ChipHistograms, generators  (ds)
    itksw-endec/   # bitstream, binary-tree compression, enc/dec cores, DecoderV1/V2,
                   #   DecodeBuffer, service frames, callbacks  (endec)
  bindings/
    py-common/     # all PyO3 #[pyclass] definitions (defs/ds/endec submodules), one rlib
    native/        # the _itksw_native cdylib: one extension module, three submodules
  python/itksw/    # pure-Python package (serdes.py kept as-is, __init__.py wrappers)
  pyproject.toml   # maturin build config
```

The three crates preserve the C++ `defs -> ds -> endec` layering (enforced by Cargo
dependency edges, mirroring `tests/check_layering.sh`).

## Building

Rust library and tests:

```sh
cargo build --release
cargo test --workspace
```

Python bindings (into the active venv, Python ≥ 3.9 via abi3):

```sh
pip install maturin
maturin develop --release
python -m pytest tests_py/test_parity.py
```

`import itksw.pix.endec as e` works exactly as with the C++/nanobind build.

## Usage — Rust

Add the crates you need (they live in this workspace):

```toml
[dependencies]
itksw-defs  = { path = "rust/crates/itksw-defs" }
itksw-ds    = { path = "rust/crates/itksw-ds" }
itksw-endec = { path = "rust/crates/itksw-endec" }
```

### Encode a hit map, then decode it back

```rust
use itksw_defs::ChipType;
use itksw_ds::{HitContainer, HitMap};   // HitContainer trait brings set_hit / count_hits into scope
use itksw_endec::{DecCore, DecCoreIntf, Encoder, EncoderOptions, HitMapRecordCallback, Options};

// Options::default() = chip ID + EoS marker on, everything else off (matches C++).
let opt = Options::default();

// Build an event: a dense HitMap of ToT values (0..=14 = hit, 15 = empty).
let mut hits = HitMap::new();
hits.set_hit(0, 0, 7);       // col, row, ToT
hits.set_hit(10, 20, 5);
hits.set_hit(399, 383, 14);

// --- encode ---
let mut encoder = Encoder::new(opt, EncoderOptions::default());
encoder.initialize();
encoder.encode_hitmap(0xff, &hits);   // 0xff = chip-ID tag
encoder.finalize();
let stream: Vec<u64> = encoder.get_data().to_vec();   // 64-bit Aurora frames

// --- decode ---
// A callback receives each decoded event; HitMapRecordCallback collects them.
let cb = HitMapRecordCallback::with_capacity(1);
let mut dec = DecCore::new(opt, cb, ChipType::Rd53c);
dec.initialize();
dec.decode_frames(&stream);
dec.finalize();

let records = dec.into_callback().take_records();
assert_eq!(records.len(), 1);
assert_eq!(records[0].hits, hits);
println!("decoded {} hits", records[0].hits.count_hits());
```

`HitVec` (sparse) works the same way — build it with `HitVec::new()` + `add_hit_coords`, encode
with `encoder.encode_hitvec(...)`, and collect with `HitVecRecordCallback`.

### Frame-by-frame decoding (DecoderV1 / DecoderV2)

For a byte stream (e.g. from hardware) use `DecoderV2` (RD53C) or `DecoderV1` (RD53B). These
consume little-endian bytes and do not use the EoS marker:

```rust
use itksw_endec::{ChipIDBehaviour, DecoderV2, HitMapRecordCallback, Options};

let opt = Options { en_eos: false, ..Options::default() };
let cb = HitMapRecordCallback::with_capacity(1024);
let mut dec = DecoderV2::new(opt, cb, ChipIDBehaviour::Filter, /*chip_id=*/0);
dec.initialize();
dec.decode(&bytes);          // &[u8]; call repeatedly for streaming input
dec.finalize();
let records = dec.into_callback().take_records();
```

Convert 64-bit frames to bytes with `f.to_le_bytes()` (see the examples).

### Decode straight into histograms

To accumulate per-pixel statistics without allocating a container per event, use
`HistogramCallback`:

```rust
use itksw_endec::{ChipIDBehaviour, DecoderV2, HistogramCallback};

let mut dec = DecoderV2::new(opt, HistogramCallback::default(), ChipIDBehaviour::Filter, 0);
dec.initialize();
dec.decode(&bytes);
dec.finalize();
let hists = dec.into_callback().histograms;
println!("total hits: {}", hists.global_hit_count());
```

### Parallel decoding (rayon)

For a large buffer of independent streams:

```rust
use itksw_defs::ChipType;
use itksw_ds::{HitVec, PixelStorageMode};
use itksw_endec::options::DataFormat;
use itksw_endec::{decode_events_parallel, decode_histograms_parallel, Options};

let fmt = DataFormat {
    chip_type: ChipType::Rd53c,
    options: Options { en_eos: false, ..Default::default() },
};

// event list (per-event HitVec records), reduced in stream order
let records = decode_events_parallel::<HitVec>(&buffer, &fmt, /*chip_mask=*/0b1111);

// or merged histograms
let hists = decode_histograms_parallel(&buffer, &fmt, PixelStorageMode::Full, 0b1111);
```

### Runnable examples

The `itksw-endec` crate ships benchmarks you can run directly:

```sh
cargo run --release --example roundtrip_example    -- 100000 0.2 42   # DecCore roundtrip
cargo run --release --example roundtrip_example_v2 -- 100000 0.2 42   # DecoderV2 (frame-by-frame)
cargo run --release --example decode_bench         -- 20000  0.2 42   # decode into HitMap/HitVec/Histogram
cargo run --release --example parallel_bench       -- 20000  0.01 42  # rayon thread scaling
```

Arguments are `<events> <occupancy> <seed>`.

## Usage — Python

After `maturin develop --release`, the package imports exactly like the C++/nanobind build:

```python
import itksw.pix.endec as e
import itksw.pix.ds as ds

o = e.Options()

# build an event
m = ds.HitMap()
m.set_hit(0, 0, 7)          # col, row, ToT
m.set_hit(10, 20, 5)
m.set_hit(399, 383, 14)

# encode
enc = e.Encoder(o, e.EncoderOptions())
enc.initialize()
enc.encode(0xFF, m)
enc.finalize()
data = enc.get_data()

# decode
cb = e.HitMapRecordCallback()
dec = cb.make_decoder(o, e.ChipType.RD53C)
dec.initialize()
dec.decode(data)
dec.finalize()
recs = cb.take_records()
assert recs[0].hits == m
```

`HitVec` is analogous (`ds.HitVec.from_tuples([(col, row, tot), ...])`, `enc.encode(mask, v)`,
`e.HitVecRecordCallback`). `serdes.py` provides file round-trips and format (de)serialization
helpers. See `tests_py/test_parity.py` for more end-to-end examples (generators, `BitFlipper`,
`HistogramCallback`).

## Verification

- `crates/itksw-endec/tests/golden_lut.rs` validates the binary-tree compression against the
  YARR golden LUT (`../tests/ItkpixQCoreEncodingLUT.h`) for **all 65 536 hitmaps** — encode
  value + bit length, and decode — the strongest correctness check for the codec.
- `crates/itksw-endec/tests/roundtrip.rs` does encode → decode → compare for single-hit sweeps
  over every quarter core, multi-hit events, random events, HitVec input, and `drop_tot`.
- `tests_py/test_parity.py` exercises the Python surface end-to-end (encode/decode, generators,
  BitFlipper, histograms on the same hardcoded frames as the C++ `test_histogram_decoder.py`,
  and `serdes.py` file round-trips).

## Feature parity

The port tracks C++ `main` HEAD, including the post-v4.0.0 additions: the frame-by-frame
`DecoderV1` (RD53B) / `DecoderV2` (RD53C) and their `DecodeBuffer` + `MemStreamProvider2`
machinery, the enriched error model (`ErrorContext`/`MemStreamContext`, the
`NON_64_BIT_ROUND_PACKET`/`INVALID_CHIP_ID`/`INVALID_SETTINGS` codes), the 3-D
`ChipHistograms::error_dist` (code × qcol × qrow), Aurora `ServiceFrame` decode/encode, and the
generic `Bitstream` reader/writer. The Python surface matches the nanobind build:
`take_all` + `HitVecDrainResult`/`HitMapDrainResult`, `ErrorRecoveryStrategy`,
`event_error_code_to_int`/`output_error_code_to_int`, `EVENT_ERROR_COUNT`/`OUTPUT_ERROR_COUNT`,
the record-callback driving methods, and the polymorphic `Hit`/`HitMap`/`HitVec` constructors
and `set_hit` overloads.

## Intentional deviations from the C++ / nanobind build

1. **Single native module.** PyO3 gives each compiled extension its own Python type objects,
   so three separate `.so`s would make an `_endec` `HitMap` a *different type* from an `_ds`
   `HitMap` (breaking `==` and argument passing; nanobind shares one registry, PyO3 does not).
   We therefore ship one `_itksw_native` extension exposing `defs`/`ds`/`endec` as submodules,
   registered in `sys.modules` under `itksw.pix.{defs,ds,endec}._{defs,ds,endec}`. The Python
   import surface (`import itksw.pix.endec`, `e.HitMap`, `e.ChipType.RD53C`, …) is unchanged.
2. **Histogram numpy arrays are copies, not zero-copy views.** `Histogram.values`/`.array` and
   `ChipHistograms.pixel_hists_*` return numpy arrays copied from the buffer. Reads are
   identical to the C++ zero-copy views; they do not write through to the histogram.
3. **RNG output differs.** The hit generators and `BitFlipper` use the `rand` crate instead of
   C++'s `std::mt19937` + `std::*_distribution`, so the *specific* random patterns differ.
   Encode/decode roundtrip correctness is unaffected.
4. **Fixed `endec/__init__.py`.** The original imported `Record`, `Drain`, `TCallback` from
   `_endec`, which never existed (only the specialized `HitVecRecord`/`HitMapRecord`/… do).
   The re-export list now uses the real names.
