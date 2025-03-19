#include "itkpix-endec/HitVec.hpp"
#include "itkpix-endec/interface/endec.hpp"

namespace itksw::itkpix::endec {
    HitVec::HitVec(const HitMap& hmap) {
        for (int col = 0; col < ItkChip::nCol; col++) {
            for (int row = 0; row < ItkChip::nRow; row++) {
                uint16_t tot = hmap(col, row);
                if (tot != 0xf) {
                    hits.push_back(hit_t(col, row, tot));
                }
            }
        }
    }

    void HitVec::clear() {
        hits.clear();
    }

    uint32_t HitVec::get_status() {
        return 0; // What does this mean?
    }

    void HitVec::add_hit(const hit_t& hit) {
        hits.push_back(hit);
    }

    void HitVec::add_hit(uint16_t col, uint16_t row, uint16_t tot) {
        hits.push_back(hit_t(col, row, tot));
    }

    void HitVec::add_qcore(uint16_t qcol, uint16_t qrow, uint64_t qtot) {
        for (int col_off = 0; col_off < 8; col_off++) {
            for (int row_off = 0; row_off < 2; row_off++) {
                auto tot = (qtot >> ((col_off + row_off*8)*4)) & 0xf;
                hits.push_back(hit_t(qcol*8 + col_off, qrow*2 + row_off, tot));
            }
        }
    }

    static_assert(itk::itkpix::endec::concepts::HitVec<HitVec, HitMap>);
}