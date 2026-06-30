if(CMAKE_VERSION VERSION_LESS 3.18)
    set(DEV_MODULE Development)
else()
    set(DEV_MODULE Development.Module)
endif()

find_package(
    Python 3.11
    COMPONENTS Interpreter ${DEV_MODULE}
    REQUIRED
)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE
        Release
        CACHE STRING "Choose the type of build." FORCE
    )
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "MinSizeRel" "RelWithDebInfo")
endif()

execute_process(
    COMMAND "${Python_EXECUTABLE}" -m nanobind --cmake_dir
    OUTPUT_STRIP_TRAILING_WHITESPACE
    OUTPUT_VARIABLE nanobind_ROOT
)
find_package(nanobind CONFIG REQUIRED)

nanobind_add_module(_defs src/itksw/pix/defs/defs.cpp)
nanobind_add_module(_ds src/itksw/pix/ds/ds.cpp)
nanobind_add_module(_endec src/itksw/pix/endec/endec.cpp)

install(TARGETS _defs LIBRARY DESTINATION itksw/pix/defs)
install(TARGETS _ds LIBRARY DESTINATION itksw/pix/ds)
install(TARGETS _endec LIBRARY DESTINATION itksw/pix/endec)
install(
    DIRECTORY ${CMAKE_SOURCE_DIR}/src/itksw/pix/
    DESTINATION itksw/pix/
    FILES_MATCHING
    PATTERN "*.py"
)

target_link_libraries(_defs PRIVATE itksw::pix_defs)
target_link_libraries(_ds PRIVATE itksw::pix_ds)
target_link_libraries(_endec PRIVATE itksw::pix_endec)

set_target_properties(_defs PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/src/itksw/pix/defs)
set_target_properties(_endec PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/src/itksw/pix/endec)
set_target_properties(_ds PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/src/itksw/pix/ds)
