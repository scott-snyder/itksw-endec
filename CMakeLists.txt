cmake_minimum_required(VERSION 3.20)
set(CMAKE_EXPORT_COMPILE_COMMANDS On)
set(CMAKE_CXX_STANDARD 20)

project(itksw_endec)
include(CMakePackageConfigHelpers)

option(ENDEC_BUILD_TESTS "Build tests" ON)
option(ENDEC_BUILD_UTILS "Build utils" ON)
option(ENDEC_BUILD_SERDES "Build serdes" ON)
option(ENDEC_BUILD_PYTHON_BINDINGS "Build Python bindings" Off)

include(cmake/deps.cmake)

if (ENDEC_BUILD_TESTS)
    find_package(Catch2 REQUIRED)	
endif ()

if (ENDEC_BUILD_SERDES)
    find_package(glaze REQUIRED)
endif ()

if (ENDEC_BUILD_UTILS)
    find_package(CLI11 REQUIRED)
endif ()

set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/src/json_serdes.cpp PROPERTIES COMPILE_FLAGS "-std=c++23")
add_compile_options(-std=c++20 -g -O3 -Werror)

# Define the library part
add_library(endec INTERFACE)
add_library(itksw::endec ALIAS endec)
target_include_directories(endec INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)
configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/itksw_endecConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/itksw_endecConfig.cmake"
    INSTALL_DESTINATION lib/cmake/itksw_endec
)
install(DIRECTORY itksw
        DESTINATION include/
        FILES_MATCHING
        PATTERN "*.ipp"
        PATTERN "*.hpp"
)

install(
        TARGETS endec
        EXPORT endecTargets
        INCLUDES DESTINATION include
)
write_basic_package_version_file(
        "${CMAKE_CURRENT_BINARY_DIR}/itksw_endecConfigVersion.cmake"
        VERSION 2.0.0
        COMPATIBILITY AnyNewerVersion
)

install(
        EXPORT endecTargets
        FILE itksw_endecTargets.cmake
        NAMESPACE itksw::
        DESTINATION lib/cmake/itksw_endec
)

install(
        FILES
        "${CMAKE_CURRENT_BINARY_DIR}/itksw_endecConfig.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/itksw_endecConfigVersion.cmake"
        DESTINATION lib/cmake/itksw_endec
)

if (ENDEC_BUILD_SERDES)
    add_library(itkpix_serdes SHARED
            src/json_serdes.cpp
            itksw/pix/endec/callbacks/JSONEventCallback.hpp
            itksw/pix/endec/json_serdes.hpp)
    target_link_libraries(itkpix_serdes PRIVATE glaze::glaze PUBLIC endec)

    install(TARGETS itkpix_serdes)
endif ()

if (ENDEC_BUILD_TESTS)
    add_executable(roundtrip_example tests/roundtrip_example.cpp)
    add_executable(histograms_roundtrip tests/histograms_roundtrip.cpp)
    set(TEST_SOURCES
            tests/test_DataFmt.cpp
            tests/test_encodeLUT.cpp
            tests/test_MemStreamProvider.cpp
            tests/test_codec.cpp
            tests/test_bitflip.cpp
            tests/test_felix_format.cpp
            tests/test_split.cpp
            tests/test_chip_id.cpp
            tests/test_ds_histogram.cpp
            tests/test_ds_chip_histograms.cpp
            tests/test_ds_histogram_callback.cpp
    )
    if (ENDEC_BUILD_SERDES)
        list(APPEND TEST_SOURCES tests/test_json.cpp)
    endif ()
    add_executable(test_all ${TEST_SOURCES})
    target_compile_options(test_all PRIVATE -g)
    add_executable(test_header_only tests/test_header_only.cpp)
    # Link the library to the executables along with Catch2
    target_link_libraries(test_all PRIVATE Catch2::Catch2WithMain)
    if (ENDEC_BUILD_SERDES)
        target_link_libraries(test_all PRIVATE endec itkpix_serdes)
    endif ()
    target_link_libraries(roundtrip_example PRIVATE endec)
    target_link_libraries(histograms_roundtrip PRIVATE endec)
    target_link_libraries(test_header_only endec)

    # Test dependency layering:
    # defs should be standalone,
    # ds only depending on defs,
    # and endec may depend on both
    enable_testing()
    include(CTest)
    include(Catch)
    catch_discover_tests(test_all)
    add_test(
        NAME layering_check
        COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_layering.sh ${CMAKE_CURRENT_SOURCE_DIR}
    )
endif ()

# Utilities
if (ENDEC_BUILD_UTILS AND ENDEC_BUILD_SERDES)
    set(CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/lib")
    set(CMAKE_INSTALL_RPATH_USE_LINK_PATH TRUE)

    set(ENDEC_UTILS
            encode_file
            decode_file
            create_format
            events_to_hitmaps
            gen_hits
    )
    foreach (util ${ENDEC_UTILS})
        add_executable(${util} utils/${util}.cpp)
        set_source_files_properties(${util} utils/${util}.cpp PROPERTIES COMPILE_FLAGS "-std=c++23")
        target_link_libraries(${util} PRIVATE itkpix_serdes endec CLI11::CLI11)
    endforeach ()

    install(TARGETS ${ENDEC_UTILS})
endif ()

# Bindings
if (ENDEC_BUILD_PYTHON_BINDINGS)
  if (CMAKE_VERSION VERSION_LESS 3.18)
      set(DEV_MODULE Development)
  else()
      set(DEV_MODULE Development.Module)
  endif()

  find_package(Python 3.9 COMPONENTS Interpreter ${DEV_MODULE} REQUIRED)

  if (NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
      set(CMAKE_BUILD_TYPE Release CACHE STRING "Choose the type of build." FORCE)
      set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "MinSizeRel" "RelWithDebInfo")
  endif()

  # Detect the installed nanobind package and import it into CMake
  execute_process(
      COMMAND "${Python_EXECUTABLE}" -m nanobind --cmake_dir
      OUTPUT_STRIP_TRAILING_WHITESPACE OUTPUT_VARIABLE nanobind_ROOT)
  find_package(nanobind CONFIG REQUIRED)

  nanobind_add_module(_defs src/itksw/pix/defs/defs.cpp)
  nanobind_add_module(_ds src/itksw/pix/ds/ds.cpp)
  nanobind_add_module(_endec src/itksw/pix/endec/endec.cpp)
  target_link_libraries(_defs PRIVATE endec)
  target_link_libraries(_endec PRIVATE endec)
  target_link_libraries(_ds PRIVATE endec)

  set_target_properties(_defs PROPERTIES
      LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/src/itksw/pix/defs
  )
  set_target_properties(_endec PROPERTIES
      LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/src/itksw/pix/endec
  )
  set_target_properties(_ds PROPERTIES
      LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/src/itksw/pix/ds
  )
endif ()
