add_library(itkpix_serdes SHARED
        src/json_serdes.cpp
        itksw/pix/endec/callbacks/JSONEventCallback.hpp
        itksw/pix/endec/json_serdes.hpp)

target_link_libraries(itkpix_serdes PRIVATE glaze::glaze PUBLIC itksw::pix_endec)

install(TARGETS itkpix_serdes)
