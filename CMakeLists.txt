cmake_minimum_required(VERSION 3.20)
set(CMAKE_EXPORT_COMPILE_COMMANDS On)
set(CMAKE_CXX_STANDARD 20)

project(itksw_endec)
include(CMakePackageConfigHelpers)
include(CheckCXXCompilerFlag)

option(ENDEC_BUILD_TESTS "Build tests" ON)
option(ENDEC_BUILD_PYTHON_BINDINGS "Build Python bindings" Off)

# Target CPU for the decode bit-ops. The hot path relies on POPCNT/BMI2 (tzcnt/blsr);
# "native" builds for the host CPU's full instruction set (mirrors the Rust build's
# target-cpu=native). The resulting binaries only run on CPUs with the same feature set --
# set to a portable baseline such as "x86-64-v3" (AVX2/BMI2, ~2015+) or "" to disable.
set(ENDEC_TARGET_ARCH "native" CACHE STRING "Value passed to -march= (empty to disable)")

# Link-time optimization across the (header-only) library and its consumers, mirroring the
# Rust build's `lto = "fat"`.
option(ENDEC_ENABLE_LTO "Enable interprocedural (link-time) optimization" ON)

if(ENDEC_BUILD_TESTS OR ENDEC_BUILD_PYTHON_BINDINGS)
    include(cmake/deps.cmake)
endif()

if(ENDEC_BUILD_TESTS)
    find_package(Catch2 REQUIRED)
endif()

add_compile_options(-std=c++20 -O3 -Werror)

if(ENDEC_TARGET_ARCH)
    check_cxx_compiler_flag("-march=${ENDEC_TARGET_ARCH}" ENDEC_HAS_MARCH)
    if(ENDEC_HAS_MARCH)
        add_compile_options("-march=${ENDEC_TARGET_ARCH}")
    else()
        message(WARNING "Compiler rejected -march=${ENDEC_TARGET_ARCH}; building without it")
    endif()
endif()

if(ENDEC_ENABLE_LTO)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT ENDEC_IPO_OK OUTPUT ENDEC_IPO_MSG)
    if(ENDEC_IPO_OK)
        set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
    else()
        message(WARNING "IPO/LTO not supported: ${ENDEC_IPO_MSG}")
    endif()
endif()

include(cmake/defs.cmake)
include(cmake/ds.cmake)
include(cmake/endec.cmake)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/itksw_endecConfig.cmake.in" "${CMAKE_CURRENT_BINARY_DIR}/itksw_endecConfig.cmake"
    INSTALL_DESTINATION lib/cmake/itksw_endec
)

install(
    DIRECTORY itksw
    DESTINATION include/
    FILES_MATCHING
    PATTERN "*.ipp"
    PATTERN "*.hpp"
)

install(
    TARGETS itksw_pix_defs itksw_pix_ds itksw_pix_endec
    EXPORT endecTargets
    INCLUDES
    DESTINATION include
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/itksw_endecConfigVersion.cmake"
    VERSION 4.0.0
    COMPATIBILITY AnyNewerVersion
)

install(
    EXPORT endecTargets
    FILE itksw_endecTargets.cmake
    NAMESPACE itksw::
    DESTINATION lib/cmake/itksw_endec
)

install(FILES "${CMAKE_CURRENT_BINARY_DIR}/itksw_endecConfig.cmake"
              "${CMAKE_CURRENT_BINARY_DIR}/itksw_endecConfigVersion.cmake" DESTINATION lib/cmake/itksw_endec
)

if(ENDEC_BUILD_TESTS)
    include(cmake/tests.cmake)
endif()

if(ENDEC_BUILD_PYTHON_BINDINGS)
    include(cmake/python.cmake)
endif()
