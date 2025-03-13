cmake_minimum_required(VERSION 3.20)
project(codec)

set(CMAKE_EXPORT_COMPILE_COMMANDS On)
set(CMAKE_CXX_STANDARD 20)
include(FetchContent)

# FetchContent_Declare(
#         Catch2
#         GIT_REPOSITORY https://github.com/catchorg/Catch2.git
#         GIT_TAG v3.4.0
# )

# FetchContent_MakeAvailable(Catch2)
find_package(Catch2 3 REQUIRED)


add_compile_options(-std=c++20 -O3 -mtune=skylake -march=skylake -mavx2)

# Define the library part with Hit.cpp
add_library(codec_library
        Hit.cpp
        QCoreHit.cpp
        HitVec.cpp
        HitMap2D.cpp
        BinaryTree.cpp
        EndecCommon.cpp
)

add_executable(roundtrip_example roundtrip_example.cpp)
add_executable(print_example print_example.cpp)
add_executable(test_all
        tests/test_HitMap.cpp
        tests/test_encodeLUT.cpp
        tests/test_codec.cpp)

# Link the library to the executables along with Catch2
target_link_libraries(test_all PRIVATE Catch2::Catch2WithMain codec_library)
target_link_libraries(roundtrip_example PRIVATE codec_library)
target_link_libraries(print_example PRIVATE codec_library)

include_directories(.)
include(CTest)
include(Catch)
catch_discover_tests(test_all)
