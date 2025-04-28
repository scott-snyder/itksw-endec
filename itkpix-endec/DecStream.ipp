#include "itkpix-endec/DecStream.hpp"
#include "itkpix-endec/BinaryTree.hpp"
#include "itkpix-endec/print_utils.hpp"

#include <cassert>

namespace itksw::itkpix::endec {

static constexpr int MAX_QCOL = ItkChip::nCCol - 1; // (0-based), TODO review, there are special codes
static constexpr int MAX_QROW = ItkChip::nQRow - 1; // (0-based)

static print<true> printer;

template <DecStreamProvider StreamProvider,
    itk::itkpix::endec::concepts::EventCallback TCallback>
DecStream<StreamProvider, TCallback>::DecStream(Options opt, EventCallback& cb
    , StreamProvider* source, DecCBType cb_behav, bool print)
    : opt_(opt), cb_(cb), source_(source), cb_behav_(cb_behav), print_(print) {
    reset_state();
}

template <DecStreamProvider StreamProvider,
    itk::itkpix::endec::concepts::EventCallback TCallback>
void DecStream<StreamProvider, TCallback>::initialize() {
    reset_state();
}

template <DecStreamProvider StreamProvider,
    itk::itkpix::endec::concepts::EventCallback TCallback>
void DecStream<StreamProvider, TCallback>::finalize() {
    if (!opt_.en_eos && state_ != DecState::EOS) {
        throw_error(EventError::TRUNCATED_STREAM);
    }
}

template <DecStreamProvider StreamProvider,
    itk::itkpix::endec::concepts::EventCallback TCallback>
inline void DecStream<StreamProvider, TCallback>::throw_error(EventError::error_t code) {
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

template <DecStreamProvider StreamProvider,
    itk::itkpix::endec::concepts::EventCallback TCallback>
inline bool DecStream<StreamProvider, TCallback>::decode_next() {
    bool did_work = true;
    uint64_t out; // output variable

    switch (state_) {
    case DecState::TAG:
        if (did_work = fetch_internal(8, &out)) {
            token_out(out, 8, TokenType::Tag);
            if (internal_tag_) {
                cb_.evt_next(out & 0xff);
            }
            else {
                cb_.evt_init(out & 0xff);
            }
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
            if (did_work = fetch_internal(3, &out)) {
                if (out == 0b111) {
                    internal_tag_ = true;
                    cb_.evt_done(); // finish old event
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
        if (did_work = fetch_internal(3, &out)) {
            cur_qcol_ |= out;
            if (cur_qcol_ == 0) {
                state_ = DecState::EOS;
            }
            else {
                token_out(out, 6, TokenType::CCol);
                cur_qcol_ --; // move to 0-based
                if (cur_qcol_ > MAX_QCOL) {
                    throw_error(EventError::QCOL_RANGE_ERROR);
                }
                state_ = DecState::CTRL_BITS;
            }
        }
        break;

    case DecState::CTRL_BITS:
        if (did_work = fetch_internal(2, &out)) {
            token_out(out, 2, TokenType::Ctrl);
            cur_is_last_ = (out & 0b10) != 0;
            cur_is_neighbour_ = (out & 0b01) != 0;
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
            if (did_work = fetch_internal(8, &out)) {
                if (out > MAX_QROW) {
                    throw_error(EventError::QROW_RANGE_ERROR);
                }
                token_out(out, 8, TokenType::QRow);
                cur_qrow_ = out;
                last_q_row_[cur_qcol_] = cur_qrow_;
                state_ = DecState::HMAP;
            }
        }
        break;

    case DecState::HMAP:
        if (did_work = peek_internal(30, &out, true)) {
            auto len = BinaryTreeLUT::decode(out, cur_hitmap_);
            if (!fetch_internal(len, &out)) {
                // can happen, because of peek_internal pad=true
                throw_error(EventError::TRUNCATED_STREAM);
            }
            token_out(out, len, TokenType::Hitmap);
            cur_hits_ = BinaryTreeLUT::hit_lut_length[cur_hitmap_];
            state_ = DecState::TOTS;
        }
        break;

    case DecState::TOTS:
        if (did_work = fetch_internal(cur_hits_*4, &out)) {
            token_out(out, 4*cur_hits_, TokenType::ToT);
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
                assert(false);
            }
            else if (cb_behav_ == DecCBType::QCORE_TOT) {
                // Unimplemented
                assert(false);
            }
            else {
                // Nothing to do
            }

            state_ = DecState::COL1;
        }
        break;

    case DecState::EOS:
        cb_.evt_done();
        did_work = false;
        break;
    }
    
    return did_work;
}

template <DecStreamProvider StreamProvider,
    itk::itkpix::endec::concepts::EventCallback TCallback>
void DecStream<StreamProvider, TCallback>::decode_all() {
    while(decode_next()) {}
}

template <DecStreamProvider StreamProvider,
    itk::itkpix::endec::concepts::EventCallback TCallback>
void DecStream<StreamProvider, TCallback>::set_source(StreamProvider* source) {
    source_ = source;
}

template <DecStreamProvider StreamProvider,
    itk::itkpix::endec::concepts::EventCallback TCallback>
inline void DecStream<StreamProvider, TCallback>::reset_state() {
    state_ = DecState::TAG;
    internal_tag_ = false;
    cur_qcol_ = 0;
    cur_qrow_ = 0;
    last_q_row_ = std::array<int, ItkChip::nCCol>{-1};
    cur_is_last_ = true;
    cur_is_neighbour_ = false;
    cur_hitmap_ = 0;
    cur_hits_ = 0;
}

template <DecStreamProvider StreamProvider,
    itk::itkpix::endec::concepts::EventCallback TCallback>
inline bool DecStream<StreamProvider, TCallback>::fetch_internal(int N_bits, uint64_t* out) {
    assert(source_ != nullptr);
    FetchResult result = source_->fetch(N_bits, out);
    
    return result != FetchResult::EndOfData;
}

// pad -> if less than N_bits are available, fill with 0 (for hitmap)
template <DecStreamProvider StreamProvider,
    itk::itkpix::endec::concepts::EventCallback TCallback>
inline bool DecStream<StreamProvider, TCallback>::peek_internal(int N_bits, uint64_t* out, bool pad) {
    assert(source_ != nullptr);
    return source_->peek(N_bits, out, pad);
}

template <DecStreamProvider StreamProvider,
    itk::itkpix::endec::concepts::EventCallback TCallback>
inline void DecStream<StreamProvider, TCallback>::token_out(uint64_t val, int N, TokenType tt) {
    if (!print_) {
        return;
    }
    switch (tt) {
        case TokenType::Tag:
            printer.tag(val);
            break;
        case TokenType::IntTag:
            printer.internal_tag(val);
            break;
        case TokenType::CCol:
            printer.ccol(val);
            break;
        case TokenType::QRow:
            printer.qrow(val);
            break;
        case TokenType::Hitmap:
            printer.hitmap(val, N, cur_hitmap_);
            break;
        case TokenType::ToT:
            printer.tot(val, N/4);
            break;
        case TokenType::Ctrl:
            printer.ctrl(val);
            break;
    }
}

}
