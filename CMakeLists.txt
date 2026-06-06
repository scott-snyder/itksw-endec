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

include(cmake/defs.cmake)
include(cmake/ds.cmake)
include(cmake/endec.cmake)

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
        TARGETS itksw_pix_defs itksw_pix_ds itksw_pix_endec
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
    include(cmake/serdes.cmake)
endif ()

if (ENDEC_BUILD_TESTS)
    include(cmake/tests.cmake)
endif ()

if (ENDEC_BUILD_UTILS AND ENDEC_BUILD_SERDES)
    include(cmake/utils.cmake)
endif ()

if (ENDEC_BUILD_PYTHON_BINDINGS)
    include(cmake/python.cmake)
endif ()
