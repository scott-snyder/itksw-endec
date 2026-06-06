add_library(itksw_pix_endec INTERFACE)
add_library(itksw::pix_endec ALIAS itksw_pix_endec)

target_link_libraries(itksw_pix_endec INTERFACE
    itksw::pix_defs
    itksw::pix_ds
)
