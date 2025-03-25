#include "itkpix-endec/Hit.hpp"
#include "itkpix-endec/utils.hpp"
#include "itkpix-endec/interface/endec.hpp"
#include <concepts>

namespace itksw::itkpix::endec {

Hit::Hit(uint16_t col, uint16_t row, uint16_t tot) : col(col), row(row), tot(tot) {}

bool Hit::operator==(const Hit& other) const {
  return col == other.col && row == other.row && tot == other.tot;
}

bool Hit::operator!=(const Hit& other) const { return !(*this == other); }

void Hit::clear() {
    tot = ZERO_TOT;
}

uint16_t Hit::get_col() {
    return col;
}

uint16_t Hit::get_row() {
    return row;
}

uint16_t Hit::get_tot() {
    return tot;
}

void Hit::set_col(uint16_t col) {
    this->col = col;
}

void Hit::set_row(uint16_t row) {
    this->row = row;
}

void Hit::set_tot(uint16_t tot) {
    this->tot = tot;
}

static_assert(itk::itkpix::endec::concepts::Hit<Hit>);

}  // namespace itk::data