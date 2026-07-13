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

enable_testing()
include(CTest)
include(Catch)
catch_discover_tests(test_all)
add_test(NAME layering_check COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_layering.sh
                                     ${CMAKE_CURRENT_SOURCE_DIR}
)
