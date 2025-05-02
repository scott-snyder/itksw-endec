#include "itkpix-endec/HitSum.hpp"

namespace itksw::itkpix::endec {

// void HitSum2D::add_hit(uint16_t col, uint16_t row) {
//     this->operator()(col, row) = this->operator()(col, row) + 1;
// }

// HitSum2D::sum_t HitSum2D::get_sum(uint16_t col, uint16_t row) {
//     return this->operator()(col, row);
// }

// void HitSum2D::add_qcore(uint16_t qcol, uint16_t qrow, uint16_t hitmap) {
//     for (int col_off = 0; col_off < 8; col_off++) {
//         for (int row_off = 0; row_off < 2; row_off++) {
//             int col, row;
//             std::tie(col, row) = qcore_to_global(qcol, qrow, col_off, row_off);
//             int index = qcore_offset_to_index(col_off, row_off);
//             if ((hitmap >> index) & 1 != 0) {
//                 this->operator()(col, row) += 1;
//             }
//         }
//     }
// }

// uint32_t HitSum2D::get_status() {
//     return 0; // ?
// }

// static_assert(itk::itkpix::endec::concepts::HitSum<HitSum2D>);

}
