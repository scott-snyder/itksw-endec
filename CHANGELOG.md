# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to
[Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [unreleased]

## [v4.1.0] (2026-10-19)

Histograms (ds):

- `Histogram::merge` adds the bins in memory order instead of looping column, row, channel through
  `operator()`. Same result, faster: the loop walks both buffers contiguously and can be vectorized.
- Fix: `ChipHistograms::merge` checks the dimensions of all six histograms before adding anything. It used to
  merge them one after another and stop at the first mismatch, leaving the earlier ones already added,
  although its documentation promised "nothing merged".

Performance:

- Different decoder optimizations.
- Added single-stream DecoderV1/DecoderV2 that use DecodeBuffer.
- Added DecodeBuffer to handle input data reordering.

Testing:

- Removed cppcheck.
- Added tests that checks the behavior or the different decoders with respect to
  end-of-stream marker configuration and presence.
- Fixed pre-commit hooks.
- Added CI performance validation tests (run on pc-itk-pix-flx-21).

Interface:

- Decoding interface now uses const input parameters.
- Removed Rust bindings. They are in https://gitlab.cern.ch/itksw/endec-rust.

## [v4.0.0] (2026-06-09)

Refactoring:

- Split utility functions into separate files, depending on what kind of utility functions they are make to_string/count_hits etc. member functions
- Remove HitMap/HitVec concepts, since they don't provide additional value at this point.
- Add HitContainer concept for a generic map of hits on the chip (2D -> HitMap, 1D -> HitVec, possibly sparse hitmap later)
- Generalize the EventRecordCallback to take different container types. This obsoletes HitMapCallback/HitVecCallback, which are now specializations of EventRecordCallback
- Moved hit generators to ds
- Update bindings to ds/endec structure
- Separate more of endec into ds and the new defs namespace
- There is a clear dependency hierarchy: defs < ds < endec. This is enforced with a test in CMakeLists.
- CMakeList split to prepare for eventual split of the packages
- No behavioural changes besides where needed to make the namespace split work, and besides removing the non-inclusive QCoreHit because it was mostly duplicate
- Moved callbacks to itksw/pix/endec/callbacks folder for organizational purposes, namespace is still ::endec
- Removed .ipps and put the code in the headers
- Removed wrap and factory folder, which are now-unused compatibility layers
- Removed get_status and HitSum from interface
- Make error enum an enum class, include Python bindings for it

Performance:

- Rename the TokenOutput to DebugEventCallback
- In the decoder, the debug output is changed from a pointer to a templated type. If one does not want debug output, there is DebugEventVoid, which should optimize away. This speeds up the decoding because the nullptr checks are gone.
- Make DecStream2 as an alternative to DecStream. It decodes in a single pass, without the state machine (so like the original version).
- Removed "fast-track" in MemStreamProvider, which actually slows down decoding

Serialization/move to Python:

- Remove glaze/serialization part of the library in C++, including the associated JSON Callbacks
    - Gets rid of CLI11 and glaze dependency
- The serialization is implemented in the Python library instead (serdes.py, packaged with the bindings)
- The command line tools to encode/decode etc. have been redone in python.
- Changes to the event format, as written in docs/fileformat.md
    - Encoded data reflects call structure to decode function
    - Decoded events have chip id, and match the EventRecord type
    - Include errors
- Can generate documentation of the Python bindings

Features:

- In histogram callback: 3D histogram for error codes: error code x qrow x qcol instead of 1D histogram of just the codes
- New errors: NON_64_BIT_ROUND_PACKET, INVALID_CHIP_ID, INVALID_SETTINGS

New decoder:

- New decoding has 2 processing stages: First, for the event data
    - split into the event streams
    - do checking/filtering/handling the chip IDs
    - optionally undo the FELIX 32-bit reordering
    Then, in the second pass, the event streams are decoded
- For this purpose, introduced the DecodeBuffer, which holds the data after the first stage
- New DecoderV1/DecoderV2 classes for single-FE decoding

Bug fixes:

- Fix bug relating to chip ID filtering in RD53B merged streams (old DecCore decoder)

## [v3.0.1] (2026-06-29)

- Fix include in ServiceFrame.hpp
- Fix error in data-merged ITkPixV1 decoding

## [v3.0.0] (2026-05-21)

- New chip histogram types + callback
- Added EventRecordCallback
- Make service frame encoding/decoding dependent on chip type, because the no auto read K-Word (0xd2) is swapped with the all auto read K-word (0xb4) for RD53B
- Add Python Bindings
- Decoder class
- Bitflip tests
- Implement drop ToT
- Fix RPATH
- Fix RD53B event splitting in the case where data comes in incomplete packets
- Fix FELIX-style input method for decoder
- Add option to make DecCore consider only data from certain chip IDs
- Move JSONOutputCallback to its own file (JSONOutputCallback.hpp/.cpp)
- Can actually retrieve result for Vec64OutputCallback now
- Fix decoding for truncated streams (evt_done call was missing, no errors were given)

## [v2.0.0] (2025-08-12)

- Refactor namespaces and include file layout
- Fix column debugging output in DecStream
- Fix (non-zero) chip ID not being put into encoder output
- Remove enable_tag option from DataFormat and EncoderOptions, JSON file format version bumped to 2

## [v1.1.1] (2025-08-04)

### Added

- Doxygen documentation

## [v1.1.0] (2025-07-30)

### Added

- Optional builds for utils and serialization

## [v1.0.2] (2025-06-30)

### Fixed

- Make encoding header-only

### Added

- Standard information files and license
- cmake exports
- Optional builds for utils and serialization support

## [v1.0.1] (2025-06-10)

### Fixed

- Fix compilation for Release configuration

## [v1.0.0] (2025-06-10)

### Added

- Initial Release

---

[v2.0.0]: https://gitlab.cern.ch/itksw/endec/-/tags/v2.0.0

[v1.1.1]: https://gitlab.cern.ch/itksw/endec/-/tags/v1.1.1

[v1.1.0]: https://gitlab.cern.ch/itksw/endec/-/tags/v1.1.0

[v1.0.2]: https://gitlab.cern.ch/itksw/endec/-/tags/v1.0.2

[v1.0.1]: https://gitlab.cern.ch/itksw/endec/-/tags/v1.0.1

[v1.0.0]: https://gitlab.cern.ch/itksw/endec/-/tags/v1.0.0
