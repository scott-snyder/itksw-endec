add_library(itksw_pix_defs INTERFACE)
add_library(itksw::pix_defs ALIAS itksw_pix_defs)

target_include_directories(itksw_pix_defs INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)
