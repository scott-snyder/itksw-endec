cmake_minimum_required(VERSION 3.20)
set(CMAKE_EXPORT_COMPILE_COMMANDS On)
set(CMAKE_CXX_STANDARD 20)


project(codec)
include(FetchContent)
include(CMakePackageConfigHelpers)

option(BUILD_TESTS "Build tests" ON)
option(BUILD_UTILS "Build utils" ON)
option(BUILD_SERDES "Build serdes" ON)

if (BUILD_TESTS)
    FetchContent_Declare(
            Catch2
            GIT_REPOSITORY https://github.com/catchorg/Catch2.git
            GIT_TAG v3.4.0
    )
    FetchContent_MakeAvailable(Catch2)
endif ()

if (BUILD_SERDES)
    FetchContent_Declare(
            glaze
            GIT_REPOSITORY https://github.com/stephenberry/glaze.git
            GIT_TAG main
            GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(glaze)
endif()

if(BUILD_UTILS)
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
add_library(itkpix_endec INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:include>
)
install(FILES
        itkpix-endec/BinaryTree.hpp
        itkpix-endec/Bitstream.hpp
        itkpix-endec/ChipArray.hpp
        itkpix-endec/DataFormat.hpp
        itkpix-endec/DecCore.hpp
        itkpix-endec/DecCore.ipp
        itkpix-endec/DecStream.hpp
        itkpix-endec/DecStream.ipp
        itkpix-endec/DecStreamDefs.hpp
        itkpix-endec/EncCore.hpp
        itkpix-endec/EncCore.ipp
        itkpix-endec/Encoder.hpp
        itkpix-endec/Encoder.ipp
        itkpix-endec/EncoderOptions.hpp
        itkpix-endec/EncStream.hpp
        itkpix-endec/EncStream.ipp
        itkpix-endec/Event.hpp
        itkpix-endec/EventCallbacks.hpp
        itkpix-endec/EventCallbacks.ipp
        itkpix-endec/Hit.hpp
        itkpix-endec/HitMap.hpp
        itkpix-endec/HitMap.ipp
        itkpix-endec/HitMapGenerator.hpp
        itkpix-endec/HitMapGenerator.ipp
        itkpix-endec/HitMapView.hpp
        itkpix-endec/HitSum.hpp
        itkpix-endec/HitSum.ipp
        itkpix-endec/HitVec.hpp
        itkpix-endec/HitVec.ipp
        itkpix-endec/ItkChip.hpp
        itkpix-endec/MemStreamProvider.hpp
        itkpix-endec/OutputCallbacks.hpp
        itkpix-endec/OutputCallbacks.ipp
        itkpix-endec/print_utils.hpp
        itkpix-endec/print_utils.ipp
        itkpix-endec/PrintTokenOutput.hpp
        itkpix-endec/PrintTokenOutput.ipp
        itkpix-endec/QCoreHit.hpp
        itkpix-endec/QCoreHitInclusive.hpp
        itkpix-endec/ServiceFrame.hpp
        itkpix-endec/ServiceFrame.ipp
        itkpix-endec/utils.hpp
        DESTINATION include/itkpix-endec
)
include_directories(itkpix_endec .)
install(
        TARGETS itkpix_endec
        EXPORT itkpix_endecTargets
        INCLUDES DESTINATION include
)
write_basic_package_version_file(
        "${CMAKE_CURRENT_BINARY_DIR}/itkpix_endecConfigVersion.cmake"
        VERSION 1.0.0
        COMPATIBILITY AnyNewerVersion
)

install(
        EXPORT itkpix_endecTargets
        FILE itkpix_endecTargets.cmake
        NAMESPACE itkpix::
        DESTINATION lib/cmake/itkpix_endec
)

install(
        FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/itkpix_endecConfig.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/itkpix_endecConfigVersion.cmake"
        DESTINATION lib/cmake/itkpix_endec
)

if (BUILD_SERDES)
    add_library(itkpix_serdes SHARED
            src/json_serdes.cpp
            itkpix-endec/JSONEventCallback.hpp
            itkpix-endec/json_serdes.hpp)
    target_link_libraries(itkpix_serdes PRIVATE glaze::glaze PUBLIC itkpix_endec)
endif ()

if (BUILD_TESTS)
    add_executable(roundtrip_example tests/roundtrip_example.cpp)
    set(TEST_SOURCES
            tests/test_DataFmt.cpp
            tests/test_encodeLUT.cpp
            tests/test_MemStreamProvider.cpp
            tests/test_codec.cpp
    )
    if(BUILD_SERDES)
        list(APPEND TEST_SOURCES tests/test_json.cpp)
    endif()
    add_executable(test_all ${TEST_SOURCES})
    add_executable(test_header_only tests/test_header_only.cpp)
    # Link the library to the executables along with Catch2
    target_link_libraries(test_all PRIVATE Catch2::Catch2WithMain)
    if(BUILD_SERDES)
        target_link_libraries(test_all PRIVATE itkpix_endec itkpix_serdes)
    endif()
    target_link_libraries(roundtrip_example PRIVATE itkpix_endec)
    target_link_libraries(test_header_only itkpix_endec)
endif ()

# Utilities
if (BUILD_UTILS AND BUILD_SERDES)
    set(ENDEC_UTILS
            encode_file
            decode_file
            create_format
            hitmaps_to_events
            gen_hits
    )
    foreach (util ${ENDEC_UTILS})
        add_executable(${util} utils/${util}.cpp)
        set_source_files_properties(${util} utils/${util}.cpp PROPERTIES COMPILE_FLAGS "-std=c++23")
        target_link_libraries(${util} PRIVATE itkpix_serdes itkpix_endec CLI11::CLI11)
    endforeach ()
    
    install(TARGETS
        encode_file
        decode_file
        create_format
        hitmaps_to_events
        gen_hits)
endif ()

include(CTest)
if(BUILD_TESTS)
    include(Catch)
    catch_discover_tests(test_all)
endif()
include(Catch)
catch_discover_tests(test_all)
