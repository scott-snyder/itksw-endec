#include "itkpix-endec/HitSum.hpp"
#include "itkpix-endec/interface/endec.hpp"
#include "itkpix-endec/utils.hpp"

#include <cstring>

namespace itksw::itkpix::endec {

// Constructors

HitSum::HitSum() {
    clear();
}

HitSum::HitSum(const HitSum &other) {
    sums = ChipArray(other.sums);
}

// Standard operators

const HitSum::sum_t& HitSum::operator()(uint16_t col, uint16_t row) const {
    return sums(col, row);
}

HitSum::sum_t& HitSum::operator()(uint16_t col, uint16_t row) {
    return sums(col, row);
};

// Interface concept functions

void HitSum::add_hit(uint16_t col, uint16_t row) {
    sums(col, row) += 1;
}

void HitSum::add_qcore(uint16_t qcol, uint16_t qrow, uint16_t hitmap) {
    iterate_hitmap(hitmap, [&] (int col_off, int row_off) {
        uint16_t col;
        uint16_t row;
        std::tie(col, row) = qcore_to_global(qcol, qrow, col_off, row_off);
        add_hit(col, row);
    });
}

HitSum::sum_t HitSum::get_sum(uint16_t col, uint16_t row) {
    return sums(col, row);
}

void HitSum::clear() {
    sums.fill_all(0);
}

uint32_t HitSum::get_status() {
    assert(false); // will be removed
    return 0;
}

// Check if we properly implement the interface
static_assert(itk::itkpix::endec::concepts::HitSum<HitSum>);

}
