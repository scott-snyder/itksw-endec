#include "interfaces/HitMap.hpp"
#include "concepts/DataFmt.hpp"
#include "interfaces/HitVec.hpp"
#include <concepts>

namespace itk::data {

HitMap2D::HitMap2D(const HitVec& hit_vec) {
    for (auto hit : hit_vec.hits) {
        add_hit(hit);
    }
}

HitMap2D::HitMap2D(const std::vector<QCoreHit>& qcore_vec) {
    for (auto h : qcore_vec) {
        set_qcore(h.get_qcol(), h.get_qrow(), h.get_qtot());
    }
}

void HitMap2D::add_hit(Hit hit) {
    this->operator()(hit.col, hit.row) = hit.tot;
}

void HitMap2D::add_hits(Hit *data, size_t n) {
    for(int i = 0;i<n;i++) {
        this->operator()(data[i].col, data[i].row) = data[i].tot;
    }
}

uint32_t HitMap2D::get_status() {
    return 0; // ?
}

uint16_t HitMap2D::get_hit(uint16_t col, uint16_t row) {
    return this->operator()(col, row);
}

void HitMap2D::set_hit(uint16_t col, uint16_t row, uint16_t tot) {
    this->operator()(col, row) = tot;
}

uint64_t HitMap2D::get_qcore(uint16_t qcol, uint16_t qrow) {
    auto qtot = 0;
    for (int col_off = 0; col_off < 8; col_off++) {
        for (int row_off = 0; row_off < 2; row_off++) {
            int col = qcol*8 + col_off;
            int row = qrow*2 + row_off;
            auto tot = get_hit(col, row);
            qtot = qtot | (tot << ((col_off + row_off*8)*4));
        }
    }
    return qtot;
}

void HitMap2D::set_qcore(uint16_t qcol, uint16_t qrow, uint64_t qtot) {
    for (int col_off = 0; col_off < 8; col_off++) {
        for (int row_off = 0; row_off < 2; row_off++) {
            auto tot = (qtot >> ((col_off + row_off*8)*4)) & 0xf;
            set_hit(qcol*8 + col_off, qrow*2 + row_off, tot);
        }
    }
}

static_assert(itk::pixel::datafmt::concepts::HitMap<HitMap2D, HitVec, std::vector<QCoreHit>>);


void HitSum2D::add_hit(uint16_t col, uint16_t row) {
    this->operator()(col, row) = this->operator()(col, row) + 1;
}

HitSum2D::sum_t HitSum2D::get_sum(uint16_t col, uint16_t row) {
    return this->operator()(col, row);
}

void HitSum2D::add_qcore(uint16_t col, uint16_t row, uint16_t hitmap) {
    for (int col_off = 0; col_off < 8; col_off++) {
        for (int row_off = 0; row_off < 2; row_off++) {
            auto hit = (hitmap >> (col_off + row_off*8)) & 0b1;
            this->operator()(col*8 + col_off, row*2 + row_off) += 1;
        }
    }
}

uint32_t HitSum2D::get_status() {
    return 0; // ?
}

static_assert(itk::pixel::datafmt::concepts::HitSum<HitSum2D>);

}  // namespace itk::data