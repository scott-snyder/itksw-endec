cmake_minimum_required(VERSION 3.20)
set(CMAKE_EXPORT_COMPILE_COMMANDS On)
set(CMAKE_CXX_STANDARD 20)


project(itksw_endec)
include(FetchContent)
include(CMakePackageConfigHelpers)

option(BUILD_TESTS "Build tests" ON)
option(BUILD_UTILS "Build utils" ON)
option(BUILD_SERDES "Build serdes" ON)
option(BUILD_PYTHON_BINDINGS "Build Python bindings" Off)

if (BUILD_TESTS)
    FetchContent_Declare(
            Catch2
            GIT_REPOSITORY https://github.com/catchorg/Catch2.git
            GIT_TAG v3.4.0
    )
    FetchContent_MakeAvailable(Catch2)
    # Catch2 ships its CTest helpers in extras/
    list(APPEND CMAKE_MODULE_PATH ${Catch2_SOURCE_DIR}/extras)
endif ()

if (BUILD_SERDES)
    FetchContent_Declare(
            glaze
            GIT_REPOSITORY https://github.com/stephenberry/glaze.git
            GIT_TAG main
            GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(glaze)
endif ()

if (BUILD_UTILS)
    FetchContent_Declare(
            cli11_proj
            QUIET
            GIT_REPOSITORY https://github.com/CLIUtils/CLI11.git
            GIT_TAG v2.3.2
    )
    FetchContent_MakeAvailable(cli11_proj)
endif ()

set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/src/json_serdes.cpp PROPERTIES COMPILE_FLAGS "-std=c++23")
add_compile_options(-std=c++20 -g -O3 -Werror)

# Define the library part
add_library(endec INTERFACE)
target_include_directories(endec INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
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
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/itksw_endecConfig.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/itksw_endecConfigVersion.cmake"
        DESTINATION lib/cmake/itksw_endec
)

if (BUILD_SERDES)
    add_library(itkpix_serdes SHARED
            src/json_serdes.cpp
            itksw/pix/endec/JSONEventCallback.hpp
            itksw/pix/endec/json_serdes.hpp)
    target_link_libraries(itkpix_serdes PRIVATE glaze::glaze PUBLIC endec)

    install(TARGETS itkpix_serdes)
endif ()

if (BUILD_TESTS)
    add_executable(roundtrip_example tests/roundtrip_example.cpp)
    set(TEST_SOURCES
            tests/test_DataFmt.cpp
            tests/test_encodeLUT.cpp
            tests/test_MemStreamProvider.cpp
            tests/test_codec.cpp
            tests/test_bitflip.cpp
            tests/test_felix_format.cpp
            tests/test_split.cpp
            tests/test_chip_id.cpp
    )
    if (BUILD_SERDES)
        list(APPEND TEST_SOURCES tests/test_json.cpp)
    endif ()
    add_executable(test_all ${TEST_SOURCES})
    target_compile_options(test_all PRIVATE -g)
    add_executable(test_header_only tests/test_header_only.cpp)
    # Link the library to the executables along with Catch2
    target_link_libraries(test_all PRIVATE Catch2::Catch2WithMain)
    if (BUILD_SERDES)
        target_link_libraries(test_all PRIVATE endec itkpix_serdes)
    endif ()
    target_link_libraries(roundtrip_example PRIVATE endec)
    target_link_libraries(test_header_only endec)
endif ()

# Utilities
if (BUILD_UTILS AND BUILD_SERDES)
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

include(CTest)
if (BUILD_TESTS)
    include(Catch)
    catch_discover_tests(test_all)
endif ()

# Bindings
if (BUILD_PYTHON_BINDINGS)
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

  nanobind_add_module(_endec src/itksw/pix/endec/endec.cpp)

  set_target_properties(_endec PROPERTIES
      LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/src/itksw/pix/endec
  )
endif ()
