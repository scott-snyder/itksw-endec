# Endec (ITkPix Encoder/Decoder)

This is a library for encoding and decoding the ITkPixV1 and ITkPixV2 output data format.
It also provides some command-line tools to deal with such data.

## [View Documentation](https://itksw-endec.docs.cern.ch/)

## Overview

### Core features

The ITkPix data format has a nested structure.
At its core, event data consists of a variable length bit stream of key information such as the event tag, quarter-core
column and row indices and the time over threshold (ToT) information. One such element is called _Token_ in the library.
These vary in bit length, and while the general order is known, some of them may be skipped depending on the
encoding/decoding state or the settings.
The token of one or more events form a _stream_.

This bit stream is packed in the 64-bit data frame of the Aurora 64b/66b protocol, which is employed by the chip.
Within the frame, a fixed number of bits (1 or 3) is used to carry the stream markers (end of stream for ITkPixV2, new
stream for ITkPixV1) and the chip ID used for identifying the origin chip when the ITkPix is used in a data-merging
configuration, where a master chip sends the hit data of multiple connected chips with its own.

The library follows this structure. The main classes are:

- **EncStream**/**DecStream** for encoding/decoding the bitstream from/to the plain event data
- **EncCore**/**DecCore** for encoding/decoding the 64 bit ITkPix frames (using EncStream/DecStream internally)
- **Encoder**/**Decoder** for using EncCore/DecCore at a higher level (_to be defined_)

The library is based around **callbacks** to pass the data to and from these objects.
The callback interfaces to be defined by the user are given in `itksw/pix/endec/intf`, together with the abstract
definition of above classes.

For example, the most likely use case for this library is the hit data decoding. To do this, define the `EventCallback`
interface

```C++
virtual void evt_init(uint8_t tag) = 0;
virtual void evt_done() = 0;
virtual void add_hit(uint16_t col, uint16_t row, uint16_t tot) = 0;
```

to collect the output, and create a `DecCore` object around it.
When inputting data to the `DecCore` object it will call the functions with the decoded hit data.
For a minimal working example of this, see `tests/test_header_only.cpp`.

One way to use callbacks is to inherit from an interface class and then pass an interface class pointer to for example
`DecCore` (runtime polymorpism).
Instead, the library is based on the **C++20** feature **concepts**, which, like the interface class, enforce certain
functions to be present in the callback, but allow the specialization to the actual callback to be done at compile
time (compile time polymorphism).
With this one can achive better optimization, but it is required to template the classes using the callback.
As such, the main part of the library is provided as **header-only**.

### Tools/tests

Besides the core functionality there is a set of command-line tools to interactively generate, encode and decode ITkPix
data.
These are essentially just an interface around the library part.

## Installation

Build the library and tests with

    cmake -B build -S .
    cmake --build build

Execute tests with

    ./build/test_all
    ./build/roundtrip_example

The inclusion of the tests and Python bindings is controlled via the CMake flags `ENDEC_BUILD_TESTS` and `ENDEC_BUILD_PYTHON_BINDINGS`.
So one could do a minimal build with

    cmake -B build -S . -DENDEC_BUILD_TESTS=Off -DENDEC_BUILD_PYTHON_BINDINGS=Off

which may be desired because tests depend on the external Catch2 library.

## Python bindings

To use/develop the Python bindings:

Ensure the `ENDEC_BUILD_BINDINGS` flag is on and build the library as described above.
Then, create a virtual environment `python -m venv venv` and `source venv/bin/activate`.
Install the python library for development `pip install -e .`.
Import as `import itksw.pix.endec as endec`.

## Building the documentation

The C++ code is documented in Doxygen format.
To build the standalone C++ documentation, install Doxygen and run:

    doxygen

This writes the Doxygen HTML output to `docs/html` and the XML output to `docs/xml`.
Sphinx uses the XML output to render the C++ reference inside the unified documentation.

Python documentation is built with Sphinx from `docs/sphinx`.
Install the documentation dependencies:

    pip install -r docs/sphinx/requirements.txt

Build the bindings before generating the Python API documentation, so Sphinx can import the extension modules:

    cmake --build build -j

Then build the unified documentation:

    doxygen
    sphinx-build -b html docs/sphinx/ docs/html

## Editor integration

### VSCode

Install the following packages on your system:
- clangd
- lldb

Install these VSCode extensions (for example in a new editor profile for this project)
- clangd (LLVM)
- LLDB DAP (LLVM)
- Python (Microsoft)
- CMake Tools (Microsoft)

With this you can:
- Display names of arguments, go to definition etc.
- Selectable build type (debug/release) and binary on the bottom
- Build and run tests in editor
- In-editor debugging (setting breakpoints, inspecting variables etc.)

## clang-tidy

You can run clang-tidy manually like so:

    clang-tidy <source file> -p build/

There is also a `.clangd` configuration file. So if your editor supports that the checks should show in the code.

## Profiling

You can profile the performance using valgrind (please be aware what optimization level is used):

    valgrind --tool=callgrind --collect-atstart=no "--toggle-collect=decode()" ./build/roundtrip_example

The output can then be analyzed, for example with

    kcachegrind callgrind.out.81728
