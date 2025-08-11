#include <pix/endec/intf/options.hpp>

namespace itksw::pix::endec {

using Options = itksw::pix::endec::Options;
using OutputError = itksw::pix::endec::OutputError;
using EventError = itksw::pix::endec::EventError;

inline std::string bool_to_string(bool b) {
    return b ? "true" : "false";
}

inline std::string options_to_string(const Options& opt) {
    std::string result = "Options{";
    result += "en_chip_id=" + bool_to_string(opt.en_chip_id) + ",";
    result += "en_l1id=" + bool_to_string(opt.en_l1id) + ",";
    result += "en_bcid=" + bool_to_string(opt.en_bcid) + ",";
    result += "en_crc=" + bool_to_string(opt.en_crc) + ",";
    result += "en_eos=" + bool_to_string(opt.en_eos) + ",";
    result += "drop_tot=" + bool_to_string(opt.drop_tot) + ",";
    result += "raw_hitmap=" + bool_to_string(opt.raw_hitmap) + "}";
    return result;
}

inline std::string out_error_to_string(const OutputError& err) {
    std::string result = "OutputError{code=";
    switch (err.code) {
        case OutputError::UNDEFINED: result += "UNDEFINED"; break;
        case OutputError::QCOL_RANGE_ERROR: result += "QCOL_RANGE_ERROR"; break;
        case OutputError::QROW_RANGE_ERROR: result += "QROW_RANGE_ERROR"; break;
        case OutputError::QROW_ORDER_ERROR: result += "QROW_ORDER_ERROR"; break;
        case OutputError::WRONG_STATE_ERROR: result += "WRONG_STATE_ERROR"; break;
        case OutputError::TOT_NOHIT_ERROR: result += "TOT_NOHIT_ERROR"; break;
        default: result += "UNKNOWN"; break;
    }
    result += ",qcol=" + std::to_string(err.qcol);
    result += ",qrow=" + std::to_string(err.qrow);
    result += "}";
    return result;
}

inline std::string evt_error_to_string(const EventError& evt) {
    std::string result = "EventError{code=";
    switch (evt.code) {
        case EventError::UNDEFINED: result += "UNDEFINED"; break;
        case EventError::DROPPED_FRAMES: result += "DROPPED_FRAMES"; break;
        case EventError::NO_ZERO_CCOL: result += "NO_ZERO_CCOL"; break;
        case EventError::TRUNCATED_STREAM: result += "TRUNCATED_STREAM"; break;
        case EventError::QCOL_RANGE_ERROR: result += "QCOL_RANGE_ERROR"; break;
        case EventError::QROW_RANGE_ERROR: result += "QROW_RANGE_ERROR"; break;
        case EventError::QROW_NOT_ASSIGNED: result += "QROW_NOT_ASSIGNED"; break;
        case EventError::QROW_ORDER_ERROR: result += "QROW_ORDER_ERROR"; break;
        case EventError::WRONG_STATE_ERROR: result += "WRONG_STATE_ERROR"; break;
        case EventError::DATA_AFTER_EOS: result += "DATA_AFTER_EOS"; break;
        case EventError::TOT_NOHIT_ERROR: result += "TOT_NOHIT_ERROR"; break;
        default: result += "UNKNOWN"; break;
    }
    result += ",qcol=" + std::to_string(evt.qcol);
    result += ",qrow=" + std::to_string(evt.qrow);
    result += "}";
    return result;
}

inline std::string dec_state_to_string(const DecState& state) {
    switch (state) {
        case DecState::TAG: return "TAG";
        case DecState::COL1: return "COL1";
        case DecState::COL2: return "COL2";
        case DecState::CTRL_BITS: return "CTRL_BITS";
        case DecState::ROW: return "ROW";
        case DecState::HMAP: return "HMAP";
        case DecState::TOTS: return "TOTS";
        case DecState::EOS: return "EOS";
        default: return "<unknown state>";
    }
}

}
