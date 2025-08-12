#pragma once

#include "itksw/pix/endec/Hit.hpp"
#include "itksw/pix/endec/utils.hpp"

#include <cstdint>

namespace itksw::pix::endec {
    // Like QCoreHit, but can also hold 0xf ToT as hit

    /**
     * @brief Stores the 16 ToT values of a quarter core of the ITkPix, allowing for 0xf ToT as hit.
     */
    struct QCoreHitInclusive {
        inline QCoreHitInclusive()
            : qcol(-1), qrow(-1), qtot(QCORE_ZERO_TOT), hitmap(0) {}

        inline  QCoreHitInclusive(uint16_t qcol, uint16_t qrow, uint64_t qtot)
            : qcol(qcol), qrow(qrow), qtot(qtot), hitmap(hitmap_from_qtot(qtot)) {}

        inline QCoreHitInclusive
            (uint16_t qcol, uint16_t qrow, uint64_t qtot, uint16_t hitmap)
            : qcol(qcol), qrow(qrow), qtot(qtot), hitmap(hitmap) {}

        inline QCoreHitInclusive(Hit& hit) {
          int qcol, qrow, qcol_off, qrow_off;
          std::tie(qcol, qrow, qcol_off, qrow_off)
              = global_to_qcore(hit.get_col(), hit.get_row());
          this->qcol = qcol;
          this->qrow = qrow;
          this->qtot = qtot_set_hit(QCORE_ZERO_TOT, qcol_off, qrow_off, hit.get_tot());
          this->hitmap = 1 << qcore_offset_to_index(qcol_off, qrow_off);
        }

        inline bool contains(uint16_t col, uint16_t row) const {
          int qcol, qrow, qcol_off, qrow_off;
          std::tie(qcol, qrow, qcol_off, qrow_off)
              = global_to_qcore(col, row);
          return qcol == this->qcol && qrow == this->qrow;
        }

        inline bool contains(Hit& hit) const {
          return contains(hit.get_col(), hit.get_row());
        }

        inline bool set_hit(uint16_t col, uint16_t row, uint8_t tot) {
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

        inline bool set_hit(Hit& hit) {
          return set_hit(hit.get_col(), hit.get_row(), hit.get_tot());
        }

        inline bool clear_hit(uint16_t col, uint16_t row) {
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

        inline bool clear_hit(Hit& hit) {
          return clear_hit(hit.get_col(), hit.get_row());
        }

        inline uint8_t get_tot(uint16_t qcol_off, uint16_t qrow_off) const {
          return qtot_get_hit(qtot, qcol_off, qrow_off);
        }

        inline bool has_hit(uint16_t qcol_off, uint16_t qrow_off) const {
          int index = qcore_offset_to_index(qcol_off, qrow_off);
          return ((hitmap >> index) & 1) == 1;
        }

        inline bool operator==(const QCoreHitInclusive& other) const {
          return this->qcol == other.qcol
                 && this->qrow == other.qrow
                 && this->qtot == other.qtot
                 && this->hitmap == other.hitmap;
        }

        inline void clear() {
          qtot = QCORE_ZERO_TOT;
          hitmap = 0;
        }

        inline bool is_empty() const {
          return qtot == QCORE_ZERO_TOT && hitmap == 0;
        }

        inline uint16_t get_qcol() const {
          return qcol;
        }

        inline uint16_t get_qrow() const {
          return qrow;
        }

        inline uint64_t get_qtot() const {
          return qtot;
        }

        inline uint16_t get_hitmap() const {
          return hitmap;
        }

        inline void set_qcol(uint16_t qcol) {
          this->qcol = qcol;
        }

        inline void set_qrow(uint16_t qrow) {
          this->qrow = qrow;
        }

        inline void set_qtot(uint64_t qtot) {
          this->qtot = qtot;
        }

        inline void set_hitmap(uint16_t hitmap) {
          this->hitmap = hitmap;
        }

        uint16_t qcol{};
        uint16_t qrow{};
        uint64_t qtot{QCORE_ZERO_TOT};
        uint16_t hitmap{};
    };
    static_assert(itksw::pix::endec::concepts::QCoreHit<QCoreHitInclusive>);
}
