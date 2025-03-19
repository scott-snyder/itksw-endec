#include "itkpix-endec/DecStream.hpp"
#include "itkpix-endec/BinaryTree.hpp"

namespace itksw::itkpix::endec {

static constexpr int MAX_QCOL = ItkChip::nCCol - 1; // (0-based), TODO review, there are special codes
static constexpr int MAX_QROW = ItkChip::nQRow - 1; // (0-based)

DecStream::DecStream(Options opt, EventCallback& cb
    , DecStreamProvider& source, DecCBType cb_behav)
    : opt_(opt), cb_ (cb_), source_(source), cb_behav_(cb_behav) {
    reset_state();
}

void DecStream::initialize() {
    reset_state();
}

void DecStream::finalize() {
    if (state_ != DecState::EOS) {
        throw_error(EventError::TRUNCATED_STREAM);
    }
}

void DecStream::throw_error(EventError::error_t code) {
    EventError error{
        .code = code,
        .qcol = (uint8_t) cur_qcol_,
        .qrow = (uint8_t) cur_qrow_
    };
    int retval = cb_.on_error(error);
    if (retval == 1) {
        // drop, TODO
    }
    else {
        //continue
    }
}

bool DecStream::decode_next() {
    bool did_work = true;
    uint64_t out; // output variable

    switch (state_) {
    case DecState::TAG:
        if (did_work = source_.fetch(8, &out)) {
            cb_.evt_init(out & 0xff);
            state_ = DecState::COL1;
        }
        break;

    case DecState::COL1:
        if (!cur_is_last_) { // skip reading col
            did_work = true;
            // cur_qcol_ stays the same
            state_ = DecState::CTRL_BITS;
        }
        else {
            if (did_work = source_.fetch(3, &out)) {
                if (out == 0b111) {
                    state_ = DecState::TAG;
                }
                else {
                    cur_qcol_ = out << 3;
                    state_ = DecState::COL2;
                }
            }
        }
        break;

    case DecState::COL2:
        if (did_work = source_.fetch(3, &out)) {
            cur_qcol_ |= out;
            if (cur_qcol_ == 0) {
                state_ = DecState::EOS;
            }
            else {
                cur_qcol_ --; // move to 0-based
                if (cur_qcol_ > MAX_QCOL) {
                    throw_error(EventError::QCOL_RANGE_ERROR);
                }
                state_ = DecState::CTRL_BITS;
            }
        }
        break;

    case DecState::CTRL_BITS:
        if (did_work = source_.fetch(2, &out)) {
            cur_is_last_ = (out & 0b10) == 1;
            cur_is_neighbour_ = (out & 0b01) == 1;
            state_ = DecState::ROW;
        }
        break;

    case DecState::ROW:
        if (cur_is_neighbour_) {
            int last = last_q_row_[cur_qcol_];
            if (last < 0) {
                throw_error(EventError::QROW_ORDER_ERROR);
                last = 0; // try with 0
            }
            cur_qrow_ = last + 1;
            last_q_row_[cur_qcol_] ++;
            state_ = DecState::HMAP;
            did_work = true;
        }
        else {
            if (did_work = source_.fetch(8, &out)) {
                if (out > MAX_QROW) {
                    throw_error(EventError::QROW_RANGE_ERROR);
                }
                cur_qrow_ = out;
                last_q_row_[cur_qcol_] = cur_qrow_;
                state_ = DecState::HMAP;
            }
        }
        break;

    case DecState::HMAP:
        if (did_work = source_.peek(30, &out)) {
            auto len = BinaryTreeLUT::decode(out, cur_hitmap_);
            if (!source_.fetch(len, &out)) {
                throw_error(EventError::UNDEFINED); // source consistency
            }
            cur_hits_ = BinaryTreeLUT::hit_lut_length[cur_hitmap_];
        }
        break;

    case DecState::TOTS:
        if (did_work = source_.fetch(cur_hits_*4, &out)) {
            if (cb_behav_ == DecCBType::HIT) {
                int hit_count = cur_hits_;
                auto h = BinaryTreeLUT::hit_lut[cur_hitmap_];
                uint16_t col_base = cur_qcol_ * ItkChip::nColInCCol;
                uint16_t row_base = cur_qrow_ * ItkChip::nRowInQRow;
                for (int i = 0; i < cur_hits_; ++i) {
                    uint16_t col = col_base + uint16_t(h[i].first);
                    uint16_t row = row_base + uint16_t(h[i].second);
                    hit_count--;
                    uint16_t tot = ((out >> (hit_count * 4)) & 0xf);
                    cb_.add_hit(col, row, tot);
                }
            }
            else if (cb_behav_ == DecCBType::HITMAP_TOT) {
                // Unimplemented
            }
            else if (cb_behav_ == DecCBType::QCORE_TOT) {
                // Unimplemented
            }
            else {
                // Nothing to do
            }

            state_ = DecState::COL1;
        }
        break;

    case DecState::EOS:
        did_work = false;
        break;
    }
    
    return did_work;
}

void DecStream::decode_all() {
    while(decode_next()) {}
}

void DecStream::reset_state() {
    state_ = DecState::TAG;
    cur_qcol_ = 0;
    cur_qrow_ = 0;
    cur_is_last_ = true;
    cur_is_neighbour_ = false;
    last_q_row_ = std::array<int, ItkChip::nCCol>{-1};
}

}