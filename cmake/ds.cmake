add_library(itksw_pix_ds INTERFACE)
add_library(itksw::pix_ds ALIAS itksw_pix_ds)

target_link_libraries(itksw_pix_ds INTERFACE
    itksw::pix_defs
)
