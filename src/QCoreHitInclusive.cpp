#include "itkpix-endec/QCoreHitInclusive.hpp"
#include "itkpix-endec/ItkChip.hpp"
#include "itkpix-endec/utils.hpp"
#include "itkpix-endec/interface/endec.hpp"

#include <concepts>

namespace itksw::itkpix::endec {

QCoreHitInclusive::QCoreHitInclusive()
    : qcol(-1), qrow(-1), qtot(QCORE_ZERO_TOT), hitmap(0) {}

QCoreHitInclusive::QCoreHitInclusive(uint16_t qcol, uint16_t qrow, uint64_t qtot)
    : qcol(qcol), qrow(qrow), qtot(qtot), hitmap(hitmap_from_qtot(qtot)) {}

QCoreHitInclusive::QCoreHitInclusive
    (uint16_t qcol, uint16_t qrow, uint64_t qtot, uint16_t hitmap)
    : qcol(qcol), qrow(qrow), qtot(qtot), hitmap(hitmap) {}

QCoreHitInclusive::QCoreHitInclusive(Hit& hit) {
    int qcol, qrow, qcol_off, qrow_off;
    std::tie(qcol, qrow, qcol_off, qrow_off)
        = global_to_qcore(hit.get_col(), hit.get_row());
    this->qcol = qcol;
    this->qrow = qrow;
    this->qtot = qtot_set_hit(QCORE_ZERO_TOT, qcol_off, qrow_off, hit.get_tot());
    this->hitmap = 1 << qcore_offset_to_index(qcol_off, qrow_off);
}

bool QCoreHitInclusive::contains(uint16_t col, uint16_t row) {
    int qcol, qrow, qcol_off, qrow_off;
    std::tie(qcol, qrow, qcol_off, qrow_off)
        = global_to_qcore(col, row);
    return qcol == this->qcol && qrow == this->qrow;
}

bool QCoreHitInclusive::contains(Hit& hit) {
    return contains(hit.get_col(), hit.get_row());
}

bool QCoreHitInclusive::set_hit(uint16_t col, uint16_t row, uint8_t tot) {
    if (contains(col, row)) {
        int qcol, qrow, qcol_off, qrow_off;
        std::tie(qcol, qrow, qcol_off, qrow_off)
            = global_to_qcore(col, row);
        this->qtot = qtot_set_hit(this->qtot, qcol_off, qrow_off, tot);
        this->hitmap = this->hitmap | (1 << qcore_offset_to_index(qcol_off, qrow_off));
        return true;
    }
    else {
        return false;
    }
}

bool QCoreHitInclusive::set_hit(Hit& hit) {
    return set_hit(hit.get_col(), hit.get_row(), hit.get_tot());
}

bool QCoreHitInclusive::clear_hit(uint16_t col, uint16_t row) {
    if (contains(col, row)) {
        int qcol, qrow, qcol_off, qrow_off;
        std::tie(qcol, qrow, qcol_off, qrow_off)
            = global_to_qcore(col, row);
        this->qtot = qtot_set_hit(this->qtot, qcol_off, qrow_off, ZERO_TOT);
        this->hitmap = this->hitmap & ~(1 << qcore_offset_to_index(qcol_off, qrow_off));
        return true;
    }
    else {
        return false;
    }
}

bool QCoreHitInclusive::clear_hit(Hit& hit) {
    return clear_hit(hit.get_col(), hit.get_row());
}

uint8_t QCoreHitInclusive::get_tot(uint16_t qcol_off, uint16_t qrow_off) {
    return qtot_get_hit(qtot, qcol_off, qrow_off);
}

bool QCoreHitInclusive::has_hit(uint16_t qcol_off, uint16_t qrow_off) {
    int index = qcore_offset_to_index(qcol_off, qrow_off);
    return ((hitmap >> index) & 1) == 1;
}

bool QCoreHitInclusive::operator==(const QCoreHitInclusive& other) const {
    return this->qcol == other.qcol
        && this->qrow == other.qrow
        && this->qtot == other.qtot
        && this->hitmap == other.hitmap;
}

void QCoreHitInclusive::clear() {
    qtot = QCORE_ZERO_TOT;
    hitmap = 0;
}

bool QCoreHitInclusive::is_empty() {
    return qtot == QCORE_ZERO_TOT && hitmap == 0;
}

uint16_t QCoreHitInclusive::get_qcol() {
    return qcol;
}

uint16_t QCoreHitInclusive::get_qrow() {
    return qrow;
}

uint64_t QCoreHitInclusive::get_qtot() {
    return qtot;
}

uint16_t QCoreHitInclusive::get_hitmap() {
    return hitmap;
}

void QCoreHitInclusive::set_qcol(uint16_t qcol) {
    this->qcol = qcol;
}

void QCoreHitInclusive::set_qrow(uint16_t qrow) {
    this->qrow = qrow;
}

void QCoreHitInclusive::set_qtot(uint64_t qtot) {
    this->qtot = qtot;
}

void QCoreHitInclusive::set_hitmap(uint16_t hitmap) {
    this->hitmap = hitmap;
}

static_assert(itk::itkpix::endec::concepts::QCoreHit<QCoreHitInclusive>);

}  // namespace itk::data