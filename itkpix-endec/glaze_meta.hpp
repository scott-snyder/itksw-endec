#include "glaze/glaze.hpp"

#include "itkpix-endec/json_serdes.hpp"

// ChipType
template <>
struct glz::meta<itksw::itkpix::endec::ChipType> {
    using enum itksw::itkpix::endec::ChipType;
    static constexpr auto value
        = enumerate(RD53B, RD53C);
};

// DataType
template <>
struct glz::meta<itksw::itkpix::endec::DataType> {
    using enum itksw::itkpix::endec::DataType;
    static constexpr auto value = enumerate(
        Format, Hitmaps, DataFrames, ChipFrames
    );
};

// Hit
template <>
struct glz::meta<itksw::itkpix::endec::Hit> {
    using T = itksw::itkpix::endec::Hit;
    static constexpr auto value = array(&T::col, &T::row, &T::tot);
};

// HitVec
template <>
struct glz::meta<itksw::itkpix::endec::HitVec> {
    static constexpr auto value = &itksw::itkpix::endec::HitVec::hits;
};
