#include "itksw/pix/endec/intf/options.hpp"
#include "itksw/pix/endec/ItkChip.hpp"

#include <nanobind/nanobind.h>
#include <nanobind/stl/tuple.h>
#include <nanobind/stl/vector.h>
#include <nanobind/stl/optional.h>
#include <nanobind/operators.h>
namespace nb = nanobind;

// using ItkChip = itkpix::frontend::ItkChip;
// // Maybe define ToTHitMap like this in HitMap.hpp?
// using HitMap = itk::utils::HitMap<itkpix::frontend::ItkChip::nCol,
//         itkpix::frontend::ItkChip::nRow, uint16_t>;
// using HitMapGen = HitMapGenerator<itkpix::frontend::ItkChip>;
// using Options = itkpix::codec::Options;

// // Convenience function for encoding a single hitmap
// std::vector<uint64_t> encode_hitmap(Options opt, HitMap const &hmap) {
//     std::vector<uint64_t> event;
//     itkpix::codec::Encoder<itkpix::codec::BitSreamVectorWriter> encoder
//         (&event, opt);
//     encoder.add_event(hmap);
//     return event;
// }

// // Convenience function for decoding a single hitmap
// std::optional<HitMap> decode_hitmap(Options opt, std::vector<uint64_t> &data) {
//     MemWrapper<uint64_t> dstream(data.data(), data.size());
//     HitMapOutput h;
//     itkpix::codec::StreamDecoder<MemWrapper<uint64_t>, HitMapOutput>
//         decoder(dstream, h);
//     decoder.decode();

//     auto& hmaps = h.get_hitmaps();
//     if (hmaps.size() != 1) {
//         return std::nullopt;
//     }
//     else {
//         return std::optional<HitMap>(hmaps[0]);
//     }
// }

using namespace itksw::pix::endec::intf;
using namespace itksw::pix::endec;

NB_MODULE(_endec, m) {
    nb::class_<ItkChip>(m, "ItkChip")
        .def_prop_ro_static("nCol", [](nb::handle) -> size_t {
            return ItkChip::nCol;
        })
        .def_prop_ro_static("nRow", [](nb::handle) -> size_t {
            return ItkChip::nRow;
        })
        .def_prop_ro_static("nColInCCol", [](nb::handle) -> size_t {
            return ItkChip::nColInCCol;
        })
        .def_prop_ro_static("nRowInQRow", [](nb::handle) -> size_t {
            return ItkChip::nRowInQRow;
        })
        .def_prop_ro_static("nCCol", [](nb::handle) -> size_t {
            return ItkChip::nCCol;
        })
        .def_prop_ro_static("nQRow", [](nb::handle) -> size_t {
            return ItkChip::nQRow;
        });
    
    nb::class_<Options>(m, "Options")
        .def(nb::init<>())
        .def_rw("en_chip_id", &Options::en_chip_id)
        .def_rw("en_l1id", &Options::en_l1id)
        .def_rw("en_bcid", &Options::en_bcid)
        .def_rw("en_crc", &Options::en_crc)
        .def_rw("en_eos", &Options::en_eos)
        .def_rw("drop_tot", &Options::drop_tot)
        .def_rw("raw_hitmap", &Options::raw_hitmap);

    // nb::class_<HitMap>(m, "HitMap")
    //     .def(nb::init<>())
    //     .def(nb::init<const HitMap&>())
    //     .def("__getitem__", [](const HitMap &hmap, std::tuple<size_t, size_t> index) {
    //             return hmap(std::get<0>(index), std::get<1>(index));
    //         }, nb::is_operator())
    //     .def("__setitem__", [](HitMap &hmap, std::tuple<size_t, size_t> index, uint16_t value) {
    //             hmap(std::get<0>(index), std::get<1>(index)) = value;
    //         }, nb::is_operator())
    //     .def("fill_all", &HitMap::fill_all)
    //     .def("clear", &HitMap::clear)
    //     .def("count_occurrences", &HitMap::count_occurrences);
    
    // nb::class_<HitMapGen>(m, "HitMapGenerator")
    //     .def(nb::init<uint32_t>())
    //     .def("clear", &HitMapGen::clear)
    //     .def("generate_with_chip_occ", &HitMapGen::generate_with_chip_occ)
    //     .def("place_N_hits", &HitMapGen::place_N_hits);

    // m.def("encode_hitmap", &encode_hitmap);
    // m.def("decode_hitmap", &decode_hitmap);
}
