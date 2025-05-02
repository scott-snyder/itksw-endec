cmake_minimum_required(VERSION 3.20)
set(CMAKE_EXPORT_COMPILE_COMMANDS On)
set(CMAKE_CXX_STANDARD 20)

file(GLOB CODEC_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
set(CODEC_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR})

if(TDAQ_CMAKE)
        tdaq_package(itkpix_endec)
        tdaq_add_library(itkpix-endec ${CODEC_SOURCES})
        install(TARGETS itkpix-endec DESTINATION lib)
        install(DIRECTORY "itkpix-endec" DESTINATION "include")
else()
        project(codec)
        include(FetchContent)

        FetchContent_Declare(
                Catch2
                GIT_REPOSITORY https://github.com/catchorg/Catch2.git
                GIT_TAG v3.4.0
        )

        FetchContent_MakeAvailable(Catch2)
        # find_package(Catch2 3 REQUIRED)

        add_compile_options(-std=c++20 -O3 -mavx2)
        # add_compile_options(-std=c++20 -g)

        # Define the library part
        add_library(itkpix_endec ${CODEC_SOURCES})
        target_include_directories(itkpix_endec PRIVATE ${CODEC_INCLUDE_DIR})

        add_executable(roundtrip_example tests/roundtrip_example.cpp)
        add_executable(print_example tests/print_example.cpp)
        add_executable(encode_file tests/encode_file.cpp)
        add_executable(decode_file tests/decode_file.cpp)
        add_executable(test_all
                tests/test_DataFmt.cpp
                tests/test_encodeLUT.cpp
                tests/test_MemStreamProvider.cpp
                tests/test_codec.cpp)

        # Link the library to the executables along with Catch2
        target_link_libraries(test_all PRIVATE Catch2::Catch2WithMain itkpix_endec)
        target_link_libraries(roundtrip_example PRIVATE itkpix_endec)
        target_link_libraries(print_example PRIVATE itkpix_endec)
        target_link_libraries(encode_file PRIVATE itkpix_endec)
        target_link_libraries(decode_file PRIVATE itkpix_endec)
        target_include_directories(test_all PRIVATE ${CODEC_INCLUDE_DIR})
        target_include_directories(roundtrip_example PRIVATE ${CODEC_INCLUDE_DIR})
        target_include_directories(print_example PRIVATE ${CODEC_INCLUDE_DIR})
        target_include_directories(encode_file PRIVATE ${CODEC_INCLUDE_DIR})
        target_include_directories(decode_file PRIVATE ${CODEC_INCLUDE_DIR})

        include_directories(.)
        include(CTest)
        include(Catch)
        catch_discover_tests(test_all)
endif()
