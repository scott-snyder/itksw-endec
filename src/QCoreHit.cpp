#include "itkpix-endec/QCoreHit.hpp"
#include "itkpix-endec/ItkChip.hpp"
#include "itkpix-endec/utils.hpp"
#include "itkpix-endec/interface/endec.hpp"

#include <concepts>

namespace itksw::itkpix::endec {

QCoreHit::QCoreHit()
    : qcol(-1), qrow(-1), qtot(QCORE_ZERO_TOT) {}

QCoreHit::QCoreHit(uint16_t qcol, uint16_t qrow, uint64_t qtot)
    : qcol(qcol), qrow(qrow), qtot(qtot) {}

QCoreHit::QCoreHit(Hit& hit) {
    int qcol, qrow, qcol_off, qrow_off;
    std::tie(qcol, qrow, qcol_off, qrow_off)
        = global_to_qcore(hit.get_col(), hit.get_row());
    this->qcol = qcol;
    this->qrow = qrow;
    this->qtot = qtot_set_hit(QCORE_ZERO_TOT, qcol_off, qrow_off, hit.get_tot());
}

bool QCoreHit::contains(uint16_t col, uint16_t row) const {
    int qcol, qrow, qcol_off, qrow_off;
    std::tie(qcol, qrow, qcol_off, qrow_off)
        = global_to_qcore(col, row);
    return qcol == this->qcol && qrow == this->qrow;
}

bool QCoreHit::contains(Hit& hit) const {
    return contains(hit.get_col(), hit.get_row());
}

bool QCoreHit::set_hit(uint16_t col, uint16_t row, uint8_t tot) {
    if (contains(col, row)) {
        int qcol, qrow, qcol_off, qrow_off;
        std::tie(qcol, qrow, qcol_off, qrow_off)
            = global_to_qcore(col, row);
        this->qtot = qtot_set_hit(this->qtot, qcol_off, qrow_off, tot);
        return true;
    }
    else {
        return false;
    }
}

bool QCoreHit::set_hit(Hit& hit) {
    return set_hit(hit.get_col(), hit.get_row(), hit.get_tot());
}

bool QCoreHit::operator==(const QCoreHit& other) const {
    return this->qcol == other.qcol
        && this->qrow == other.qrow
        && this->qtot == other.qtot;
}

void QCoreHit::clear() {
    qtot = QCORE_ZERO_TOT;
}

bool QCoreHit::is_empty() {
    return qtot == QCORE_ZERO_TOT;
}

uint16_t QCoreHit::get_qcol() const {
    return qcol;
}

uint16_t QCoreHit::get_qrow() const {
    return qrow;
}

uint64_t QCoreHit::get_qtot() const {
    return qtot;
}

void QCoreHit::set_qcol(uint16_t qcol) {
    this->qcol = qcol;
}

void QCoreHit::set_qrow(uint16_t qrow) {
    this->qrow = qrow;
}

void QCoreHit::set_qtot(uint64_t qtot) {
    this->qtot = qtot;
}

static_assert(itk::itkpix::endec::concepts::QCoreHit<QCoreHit>);

}  // namespace itk::data
