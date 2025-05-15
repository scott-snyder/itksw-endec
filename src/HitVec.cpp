#include "itkpix-endec/HitVec.hpp"
#include "itkpix-endec/interface/endec.hpp"

#include <algorithm>

namespace itksw::itkpix::endec {

HitVec::HitVec(const HitMap& hmap) {
    hmap.iterate_hits([&] (Hit hit) {
        add_hit(hit);
    });
}

HitVec::HitVec(std::vector<HitVec::hit_t>&& hits)
    : hits(std::move(hits)) {}

HitVec::HitVec(const std::vector<HitVec::hit_t>& hits)
    : hits(hits) {}

HitVec::HitVec(const HitVec& hitvec) {
    hitvec.iterate_hits([&] (Hit hit) {
        hits.emplace_back(hit);
    });
}

HitVec::HitVec(HitVec&& hitvec) noexcept
    : hits(std::move(hitvec.hits)) {}

HitVec::HitVec(const std::vector<QCoreHit>& qcore_vec) {
    for (const auto& qcore : qcore_vec) {
        add_qcore(qcore.get_qcol(), qcore.get_qrow(), qcore.get_qtot());
    }
}

HitVec::HitVec(std::initializer_list<hit_t> hits)
    : hits(hits) {}

// Operators

bool HitVec::contains(const HitVec& other) const {
    return std::ranges::all_of(other.hits, [&](const auto& other_hit) {
        return get_hit(other_hit.col, other_hit.row) == other_hit.tot;
    });
}

bool HitVec::operator==(const HitVec& other) const {
    // Set-like comparison
    return contains(other) && other.contains(*this);
}

bool HitVec::operator!=(const HitVec& other) const {
    return !(this->operator==(other));
}

void HitVec::reorder_by_qcore() {
    std::sort(hits.begin(), hits.end(), [](const Hit& a, const Hit& b) {
        return a.get_qcore_index() < b.get_qcore_index();
    });
}

// HitMap functions

void HitVec::clear() {
    hits.clear();
}

uint32_t HitVec::get_status() {
    assert(false); // will be removed in the future
    return 0;
}

void HitVec::add_hit(const hit_t& hit) {
    if (hit.get_tot() != ZERO_TOT
        && std::find(hits.begin(), hits.end(), hit) == hits.end()) {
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

// HitMap interface

uint16_t HitVec::get_hit(uint16_t col, uint16_t row) const {
    auto maybe_hit = std::find_if(hits.begin(), hits.end(), [&col, &row] (Hit hit) {
         return hit.get_col() == col && hit.get_row() == row;
    });
    if (maybe_hit == hits.end()) {
        return ZERO_TOT;
    }
    else {
        return maybe_hit->get_tot();
    }
}

void HitVec::set_hit(uint16_t col, uint16_t row, uint16_t tot) {
    add_hit(col, row, tot);
}

uint64_t HitVec::get_qcore(uint16_t qcol, uint16_t qrow) const {
    uint64_t qtot = QCORE_ZERO_TOT;
    for (size_t qcol_off = 0; qcol_off < ItkChip::nColInCCol; qcol_off ++) {
        for (size_t qrow_off = 0; qrow_off < ItkChip::nRowInQRow; qrow_off ++) {
            int global_col, global_row;
            std::tie(global_col, global_row) = qcore_to_global(qcol, qrow, qcol_off, qrow_off);
            qtot = qtot_set_hit(qtot, qcol_off, qrow_off, get_hit(global_col, global_row));
        }
    }
    return qtot;
}

void HitVec::set_qcore(uint16_t qcol, uint16_t qrow, uint64_t qtot) {
    add_qcore(qcol, qrow, qtot);
}

void HitVec::set_hit(Hit& hit) {
    set_hit(hit.col, hit.row, hit.tot);
}

void HitVec::set_hit(Hit&& hit) {
    set_hit(hit.col, hit.row, hit.tot);
}

// Helper functions

int count_hits(const HitVec& hitvec) {
    return hitvec.hits.size();
}

double occupancy(const HitVec& hitvec) {
    return hitvec.hits.size()/ItkChip::nPixels;
}

static_assert(itk::itkpix::endec::concepts::HitVec<HitVec, HitMap>);
// HitVec also can be used as a HitMap
static_assert(itk::itkpix::endec::concepts::HitMap<HitVec, HitVec, std::vector<QCoreHit>>);

}
