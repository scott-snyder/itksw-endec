#include "interfaces/QCoreHit.hpp"
#include "concepts/DataFmt.hpp"
#include <concepts>

namespace itk::data {
QCoreHit::QCoreHit(uint16_t qcol, uint16_t qrow, uint64_t qtot) : qcol(qcol), qrow(qrow), qtot(qtot) {}

bool QCoreHit::operator==(const QCoreHit& other) const {
    return this->qcol == other.qcol && this->qrow == other.qrow && this->qtot == other.qtot;
}

void QCoreHit::clear() {
    qtot = 0; // 0xffffffffffffffff ?
}

uint16_t QCoreHit::get_qcol() {
    return qcol;
}

uint16_t QCoreHit::get_qrow() {
    return qrow;
}

uint64_t QCoreHit::get_qtot() {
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

static_assert(itk::pixel::datafmt::concepts::QCoreHit<QCoreHit>);

}  // namespace itk::data