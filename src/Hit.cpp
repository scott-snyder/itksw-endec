#include "itkpix-endec/Hit.hpp"
#include "itkpix-endec/utils.hpp"
#include "itkpix-endec/interface/endec.hpp"

namespace itksw::itkpix::endec {

Hit::Hit(uint16_t col, uint16_t row, uint16_t tot) : col(col), row(row), tot(tot) {}

bool Hit::operator==(const Hit& other) const {
  return col == other.col && row == other.row && tot == other.tot;
}

bool Hit::operator!=(const Hit& other) const { return !(*this == other); }

void Hit::clear() {
    tot = ZERO_TOT;
}

uint16_t Hit::get_col() const {
    return col;
}

uint16_t Hit::get_row() const {
    return row;
}

uint16_t Hit::get_tot() const {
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

size_t Hit::get_qcore_index() const {
    int qcol;
    int qrow;
    int qcoff;
    int qroff;
    std::tie(qcol, qrow, qcoff, qroff) = global_to_qcore(col, row);
    assert(qcol >= 0);
    assert(qrow >= 0);
    return qcol * ItkChip::nQRow + qrow;
}

static_assert(itk::itkpix::endec::concepts::Hit<Hit>);

}  // namespace itk::data
