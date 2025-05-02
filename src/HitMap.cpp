#include "itkpix-endec/HitMap.hpp"
#include "itkpix-endec/interface/endec.hpp"
#include "itkpix-endec/HitVec.hpp"
#include "itkpix-endec/utils.hpp"

#include <concepts>
#include <cstring>

namespace itksw::itkpix::endec {

// Constructors

HitMap::HitMap() {
    tots = std::make_unique<ArrayType>(); // allocate
    clear();
}

HitMap::HitMap(const HitMap &other) {
    tots = std::make_unique<ArrayType>(); // allocate
    std::memcpy(tots.get(), other.tots.get(), sizeof(ArrayType));
}

HitMap::HitMap(HitMap &&other) noexcept = default;

HitMap::HitMap(const HitVec& hit_vec) {
    tots = std::make_unique<ArrayType>(); // allocate
    clear();
    for (auto hit : hit_vec.hits) {
        set_hit(hit);
    }
}

HitMap::HitMap(const std::vector<QCoreHit>& qcore_vec) {
    tots = std::make_unique<ArrayType>(); // allocate
    clear();
    for (auto& h : qcore_vec) {
        set_qcore(h.get_qcol(), h.get_qrow(), h.get_qtot());
    }
}

// Destructor

HitMap::~HitMap() = default;

// Standard operators

HitMap& HitMap::operator=(const HitMap &other) {
    if (this != &other) {
        *tots = *(other.tots);
    }
    return *this;
}

HitMap& HitMap::operator=(HitMap &&other) noexcept = default;

const uint16_t& HitMap::operator()(uint16_t col, uint16_t row) const {
    return (*tots)[col][row];
}

uint16_t& HitMap::operator()(uint16_t col, uint16_t row) {
    return (*tots)[col][row];
};

bool HitMap::operator==(const HitMap &other) const {
    return *tots == *(other.tots);
}

bool HitMap::operator!=(const HitMap &other) const {
    return !(*this == other);
}

// Helper functions

void HitMap::fill_all(uint16_t value) {
    for (auto& row : *tots) {
        std::fill(row.begin(), row.end(), value);
    }
}

// Interface concept functions

void HitMap::clear() {
    fill_all(ZERO_TOT);
}

uint16_t HitMap::get_hit(uint16_t col, uint16_t row) const {
    return this->operator()(col, row);
}

void HitMap::set_hit(uint16_t col, uint16_t row, uint16_t tot) {
    this->operator()(col, row) = tot;
}

uint64_t HitMap::get_qcore(uint16_t qcol, uint16_t qrow) const {
    auto qtot = 0;
    for (int col_off = 0; col_off < 8; col_off++) {
        for (int row_off = 0; row_off < 2; row_off++) {
            int col, row;
            std::tie(col, row) = qcore_to_global(qcol, qrow, col_off, row_off);
            auto tot = get_hit(col, row);
            qtot = qtot_set_hit(qtot, col_off, row_off, tot);
        }
    }
    return qtot;
}

void HitMap::set_qcore(uint16_t qcol, uint16_t qrow, uint64_t qtot) {
    for (int col_off = 0; col_off < 8; col_off++) {
        for (int row_off = 0; row_off < 2; row_off++) {
            int col, row;
            std::tie(col, row) = qcore_to_global(qcol, qrow, col_off, row_off);
            auto tot = qtot_get_hit(qtot, col_off, row_off);
            set_hit(col, row, tot);
        }
    }
}

uint32_t HitMap::get_status() {
    return 0; // ?
}

// Others

void HitMap::set_hit(Hit& hit) {
    set_hit(hit.col, hit.row, hit.tot);
}

// Iterating

void HitMap::iterate_hits(PixelIterFN fn) const {
    for (size_t col = 0; col < ItkChip::nCol; col ++) {
        for (size_t row = 0; row < ItkChip::nRow; row ++) {
            uint16_t tot = get_hit(col, row);
            if (tot != ZERO_TOT) {
                fn(col, row, tot);
            }
        }
    }
}

void HitMap::iterate_pixels(PixelIterFN fn) const {
    for (size_t col = 0; col < ItkChip::nCol; col ++) {
        for (size_t row = 0; row < ItkChip::nRow; row ++) {
            fn(col, row, get_hit(col, row));
        }
    }
}

// Helper functions

int count_hits(const HitMap& hitmap) {
  int count = 0;
  hitmap.iterate_hits([&] (uint16_t col, uint16_t row, uint16_t tot) {
    count += 1;
  });
  return count;
}

double occupancy(const HitMap& hitmap) {
  return (double) count_hits(hitmap) / ItkChip::nPixels;
}

// Check if we properly implement the interface
static_assert(itk::itkpix::endec::concepts::HitMap<HitMap, HitVec, std::vector<QCoreHit>>);

}
