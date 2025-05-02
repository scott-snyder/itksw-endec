#include "itkpix-endec/HitVec.hpp"
#include "itkpix-endec/interface/endec.hpp"

#include <algorithm>

namespace itksw::itkpix::endec {

HitVec::HitVec(const HitMap& hmap) {
    hmap.iterate_hits([&] (Hit hit) {
        hits.emplace_back(hit);
    });
}

HitVec::HitVec(std::vector<HitVec::hit_t>&& hits)
    : hits(std::move(hits)) {}

HitVec::HitVec(const std::vector<HitVec::hit_t>& hits)
    : hits(hits) {}

HitVec::HitVec(const HitVec& hitvec) {
    hitvec.iterate_hits([&] (Hit hit) { hits.emplace_back(hit); });
}

HitVec::HitVec(HitVec&& hitvec)
    : hits(std::move(hitvec.hits)) {}

void HitVec::clear() {
    hits.clear();
}

uint32_t HitVec::get_status() {
    return 0; // What does this mean?
}

void HitVec::add_hit(const hit_t& hit) {
    if (std::find(hits.begin(), hits.end(), hit) == hits.end()) {
        hits.push_back(hit);
    }
}

void HitVec::add_hit(uint16_t col, uint16_t row, uint16_t tot) {
    add_hit(hit_t(col, row, tot));
}

void HitVec::add_qcore(uint16_t qcol, uint16_t qrow, uint64_t qtot) {
    iterate_qtot(qtot, [&] (int qcol_off, int qrow_off, uint8_t tot) {
        add_hit(hit_t(qcol+qcol_off, qrow+qrow_off, tot));
    });
}

void HitVec::iterate_hits(std::function<void(Hit hit)> fn) const {
    for (auto& hit : hits) {
        fn(hit);
    }
}

// Helper functions

int count_hits(const HitVec& hitvec) {
    return hitvec.hits.size();
}

double occupancy(const HitVec& hitvec) {
    return hitvec.hits.size()/ItkChip::nPixels;
}

static_assert(itk::itkpix::endec::concepts::HitVec<HitVec, HitMap>);

}
