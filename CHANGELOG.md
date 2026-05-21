# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to
[Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [unreleased]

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
