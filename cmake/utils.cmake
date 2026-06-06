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
    target_link_libraries(${util} PRIVATE itkpix_serdes itksw::pix_endec CLI11::CLI11)
endforeach ()

install(TARGETS ${ENDEC_UTILS})
