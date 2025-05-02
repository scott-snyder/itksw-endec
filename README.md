# Codec (ITkPix Encoder/Decoder)

Build with

    cmake -B build -S .
    cmake --build build

Execute tests with

    ./build/test_all
    ./build/roundtrip_example

## Profiling

You can profile the performance using valgrind (please be aware what optimization level is used):

    valgrind --tool=callgrind --collect-atstart=no "--toggle-collect=decode()" ./build/roundtrip_example

The output can then be analyzed, for example with

    kcachegrind callgrind.out.81728
