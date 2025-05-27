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
        FetchContent_Declare(
                glaze
                GIT_REPOSITORY https://github.com/stephenberry/glaze.git
                GIT_TAG main
                GIT_SHALLOW TRUE
        )
        FetchContent_MakeAvailable(glaze)
        FetchContent_Declare(
            cli11_proj
            QUIET
            GIT_REPOSITORY https://github.com/CLIUtils/CLI11.git
            GIT_TAG v2.3.2
        )
        FetchContent_MakeAvailable(cli11_proj)

        # find_package(Catch2 3 REQUIRED)

        # add_compile_options(-std=c++20 -O3 -mavx2)
        set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/src/json_serdes.cpp PROPERTIES COMPILE_FLAGS "-std=c++23")
        add_compile_options(-std=c++20 -g -O3)

        # Define the library part
        add_library(itkpix_endec ${CODEC_SOURCES})
        target_include_directories(itkpix_endec PRIVATE ${CODEC_INCLUDE_DIR})
        target_link_libraries(itkpix_endec PRIVATE glaze::glaze)

        add_executable(roundtrip_example tests/roundtrip_example.cpp)
        add_executable(test_all
                tests/test_DataFmt.cpp
                tests/test_json.cpp
                tests/test_encodeLUT.cpp
                tests/test_MemStreamProvider.cpp
                tests/test_codec.cpp)
        add_executable(test_header_only tests/test_header_only.cpp)

        # Link the library to the executables along with Catch2
        target_link_libraries(test_all PRIVATE Catch2::Catch2WithMain itkpix_endec)
        target_link_libraries(roundtrip_example PRIVATE itkpix_endec)
        # No link to header only
        target_include_directories(test_all PRIVATE ${CODEC_INCLUDE_DIR})
        target_include_directories(roundtrip_example PRIVATE ${CODEC_INCLUDE_DIR})
        target_include_directories(test_header_only PRIVATE ${CODEC_INCLUDE_DIR})

        # Utilities
        set(ENDEC_UTILS
            encode_file
            decode_file
            create_format
            hitmaps_to_events
            gen_hits
        )
        foreach(util ${ENDEC_UTILS})
            add_executable(${util} utils/${util}.cpp)
            set_source_files_properties(${util} utils/${util}.cpp PROPERTIES COMPILE_FLAGS "-std=c++23")
            target_link_libraries(${util} PRIVATE itkpix_endec CLI11::CLI11)
            target_include_directories(${util} PRIVATE ${CODEC_INCLUDE_DIR})
        endforeach()

        include_directories(.)
        include(CTest)
        include(Catch)
        catch_discover_tests(test_all)
endif()
