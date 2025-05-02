#include "itkpix-endec/HitMap.hpp"
#include "itkpix-endec/interface/endec.hpp"
#include "itkpix-endec/HitVec.hpp"
#include "itkpix-endec/utils.hpp"

namespace itksw::itkpix::endec {

HitMap2D::HitMap2D() {
    fill_all(ZERO_TOT);
}

HitMap2D::HitMap2D(const HitVec& hit_vec) {
    fill_all(ZERO_TOT);
    for (auto hit : hit_vec.hits) {
        add_hit(hit);
    }
}

HitMap2D::HitMap2D(const std::vector<QCoreHit>& qcore_vec) {
    fill_all(ZERO_TOT);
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
    uint64_t qtot = 0;
    for (int col_off = 0; col_off < 8; col_off++) {
        for (int row_off = 0; row_off < 2; row_off++) {
            int col;
            int row;
            std::tie(col, row) = qcore_to_global(qcol, qrow, col_off, row_off);
            auto tot = get_hit(col, row);
            qtot = qtot_set_hit(qtot, col_off, row_off, tot);
        }
    }
    return qtot;
}

void HitMap2D::set_qcore(uint16_t qcol, uint16_t qrow, uint64_t qtot) {
    for (int col_off = 0; col_off < 8; col_off++) {
        for (int row_off = 0; row_off < 2; row_off++) {
            int col;
            int row;
            std::tie(col, row) = qcore_to_global(qcol, qrow, col_off, row_off);
            auto tot = qtot_get_hit(qtot, col_off, row_off);
            set_hit(col, row, tot);
        }
    }
}

size_t HitMap2D::hits() {
    size_t counts = 0;
    for(const auto &d: data_) if(d != ZERO_TOT) counts++;
    return counts;
}

static_assert(itk::itkpix::endec::concepts::HitMap<HitMap2D, HitVec, std::vector<QCoreHit>>);


void HitSum2D::add_hit(uint16_t col, uint16_t row) {
    this->operator()(col, row) = this->operator()(col, row) + 1;
}

HitSum2D::sum_t HitSum2D::get_sum(uint16_t col, uint16_t row) {
    return this->operator()(col, row);
}

void HitSum2D::add_qcore(uint16_t qcol, uint16_t qrow, uint16_t hitmap) {
    for (int col_off = 0; col_off < 8; col_off++) {
        for (int row_off = 0; row_off < 2; row_off++) {
            int col;
            int row;
            std::tie(col, row) = qcore_to_global(qcol, qrow, col_off, row_off);
            int index = qcore_offset_to_index(col_off, row_off);
            if ((hitmap >> index) & 1 != 0) {
                this->operator()(col, row) += 1;
            }
        }
    }
}

uint32_t HitSum2D::get_status() {
    return 0; // ?
}

static_assert(itk::itkpix::endec::concepts::HitSum<HitSum2D>);

}  // namespace itk::data
