add_executable(roundtrip_example tests/roundtrip_example.cpp)
add_executable(roundtrip_example_v2 tests/roundtrip_example_v2.cpp)
add_executable(histograms_roundtrip tests/histograms_roundtrip.cpp)
add_executable(debug_print_example tests/debug_print_example.cpp)

set(TEST_SOURCES
    tests/test_DataFmt.cpp
    tests/test_encodeLUT.cpp
    tests/test_MemStreamProvider.cpp
    tests/test_codec.cpp
    tests/test_bitflip.cpp
    tests/test_decoder_continuation.cpp
    tests/test_felix_format.cpp
    tests/test_DecoderV1.cpp
    tests/test_DecoderV2.cpp
    tests/test_split.cpp
    tests/test_chip_id.cpp
    tests/test_ds_histogram.cpp
    tests/test_ds_chip_histograms.cpp
    tests/test_ds_histogram_callback.cpp
    tests/test_eos_decoding.cpp
)

add_executable(test_all ${TEST_SOURCES})
target_compile_options(test_all PRIVATE -g)
add_executable(test_header_only tests/test_header_only.cpp)

target_link_libraries(test_all PRIVATE Catch2::Catch2WithMain itksw::pix_endec)

target_link_libraries(roundtrip_example PRIVATE itksw::pix_endec)
target_link_libraries(roundtrip_example_v2 PRIVATE itksw::pix_endec)
target_link_libraries(histograms_roundtrip PRIVATE itksw::pix_endec)
target_link_libraries(debug_print_example PRIVATE itksw::pix_endec)
target_link_libraries(test_header_only PRIVATE itksw::pix_endec)

# Parallel-decode throughput benchmark (uses OpenMP if available).
add_executable(bench_parallel tests/bench_parallel.cpp)
target_compile_options(bench_parallel PRIVATE -O3)
target_link_libraries(bench_parallel PRIVATE itksw::pix_endec)
find_package(OpenMP QUIET)
if(OpenMP_CXX_FOUND)
    target_link_libraries(bench_parallel PRIVATE OpenMP::OpenMP_CXX)
else()
    message(STATUS "OpenMP not found: bench_parallel will run single-threaded")
endif()

# Multiprocess (fork + shared memory) histogram-decode benchmark.
add_executable(bench_multiprocess tests/bench_multiprocess.cpp)
target_compile_options(bench_multiprocess PRIVATE -O3)
target_link_libraries(bench_multiprocess PRIVATE itksw::pix_endec)
if(OpenMP_CXX_FOUND)
    target_link_libraries(bench_multiprocess PRIVATE OpenMP::OpenMP_CXX)
endif()

# Calibration-scan accumulation benchmark (reset-every-N-events, per-thread result maps).
add_executable(bench_calib_scan tests/bench_calib_scan.cpp)
target_compile_options(bench_calib_scan PRIVATE -O3)
target_link_libraries(bench_calib_scan PRIVATE itksw::pix_endec)
if(OpenMP_CXX_FOUND)
    target_link_libraries(bench_calib_scan PRIVATE OpenMP::OpenMP_CXX)
endif()

# Benchmark from data file
add_executable(bench_from_file_deccore tests/bench_from_file_deccore.cpp
    tests/TxtFileReader.hpp tests/TxtFileReader.cpp)
target_compile_options(bench_from_file_deccore PRIVATE -O3)
target_link_libraries(bench_from_file_deccore PRIVATE itksw::pix_endec)

# Benchmark from data file
add_executable(bench_from_file_decoderv2 tests/bench_from_file_decoderv2.cpp
    tests/TxtFileReader.hpp tests/TxtFileReader.cpp)
target_compile_options(bench_from_file_decoderv2 PRIVATE -O3)
target_link_libraries(bench_from_file_decoderv2 PRIVATE itksw::pix_endec)

# Benchmark from data file
add_executable(test_decoder_consistency tests/test_decoder_consistency.cpp
    tests/TxtFileReader.hpp tests/TxtFileReader.cpp)
target_link_libraries(test_decoder_consistency PRIVATE itksw::pix_endec)

# Simple test execs for quick debugging
add_executable(test_decoding_simple tests/test_decoding_simple.cpp)
target_link_libraries(test_decoding_simple PRIVATE itksw::pix_endec)

enable_testing()
include(CTest)
include(Catch)
catch_discover_tests(test_all)
add_test(NAME layering_check COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_layering.sh
                                     ${CMAKE_CURRENT_SOURCE_DIR}
)
