#include <itksw/pix/endec/intf/EventCallback.hpp>
#include <itksw/pix/endec/intf/options.hpp>
#include <itksw/pix/endec/intf/outcallback.hpp>

namespace itksw::pix::endec {

inline std::string bool_to_string(bool b) { return b ? "true" : "false"; }

inline std::string options_to_string(const intf::Options& opt) {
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

inline std::string token_type_to_string(const TokenType tt) {
  switch (tt) {
    case TokenType::Tag:
      return "Tag";
    case TokenType::IntTag:
      return "IntTag";
    case TokenType::CCol:
      return "CCol";
    case TokenType::QRow:
      return "QRow";
    case TokenType::Hitmap:
      return "Hitmap";
    case TokenType::ToT:
      return "ToT";
    case TokenType::Ctrl:
      return "Ctrl";
    default:
      return "UNKNOWN";
  }
}

inline std::string out_error_to_string(const intf::OutputError& err) {
  std::string result = "OutputError{code=";
  switch (err.code) {
    case intf::OutputError::UNDEFINED:
      result += "UNDEFINED";
      break;
    case intf::OutputError::QCOL_RANGE_ERROR:
      result += "QCOL_RANGE_ERROR";
      break;
    case intf::OutputError::QROW_RANGE_ERROR:
      result += "QROW_RANGE_ERROR";
      break;
    case intf::OutputError::QROW_ORDER_ERROR:
      result += "QROW_ORDER_ERROR";
      break;
    case intf::OutputError::WRONG_STATE_ERROR:
      result += "WRONG_STATE_ERROR";
      break;
    case intf::OutputError::TOT_NOHIT_ERROR:
      result += "TOT_NOHIT_ERROR";
      break;
    default:
      result += "UNKNOWN";
      break;
  }
  result += ",qcol=" + std::to_string(err.qcol);
  result += ",qrow=" + std::to_string(err.qrow);
  result += "}";
  return result;
}

inline std::string evt_error_to_string(const intf::EventError& evt) {
  std::string result = "EventError{code=";
  switch (evt.code) {
    case intf::EventError::UNDEFINED:
      result += "UNDEFINED";
      break;
    case intf::EventError::DROPPED_FRAMES:
      result += "DROPPED_FRAMES";
      break;
    case intf::EventError::NO_ZERO_CCOL:
      result += "NO_ZERO_CCOL";
      break;
    case intf::EventError::TRUNCATED_STREAM:
      result += "TRUNCATED_STREAM";
      break;
    case intf::EventError::QCOL_RANGE_ERROR:
      result += "QCOL_RANGE_ERROR";
      break;
    case intf::EventError::QROW_RANGE_ERROR:
      result += "QROW_RANGE_ERROR";
      break;
    case intf::EventError::QROW_NOT_ASSIGNED:
      result += "QROW_NOT_ASSIGNED";
      break;
    case intf::EventError::QROW_ORDER_ERROR:
      result += "QROW_ORDER_ERROR";
      break;
    case intf::EventError::WRONG_STATE_ERROR:
      result += "WRONG_STATE_ERROR";
      break;
    case intf::EventError::DATA_AFTER_EOS:
      result += "DATA_AFTER_EOS";
      break;
    case intf::EventError::TOT_NOHIT_ERROR:
      result += "TOT_NOHIT_ERROR";
      break;
    default:
      result += "UNKNOWN";
      break;
  }
  result += ",qcol=" + std::to_string(evt.qcol);
  result += ",qrow=" + std::to_string(evt.qrow);
  result += "}";
  return result;
}

inline std::string dec_state_to_string(const DecState& state) {
  switch (state) {
    case DecState::TAG:
      return "TAG";
    case DecState::COL1:
      return "COL1";
    case DecState::COL2:
      return "COL2";
    case DecState::CTRL_BITS:
      return "CTRL_BITS";
    case DecState::ROW:
      return "ROW";
    case DecState::HMAP:
      return "HMAP";
    case DecState::TOTS:
      return "TOTS";
    case DecState::EOS:
      return "EOS";
    default:
      return "<unknown state>";
  }
}

inline std::string hitmap_to_string(const HitMap& hmap) {
  std::string result = "HitMap[";
  hmap.iterate_hits([&](Hit hit) {
    result += std::format("[{},{},{}],", hit.col, hit.row, hit.tot);
  });
  if (!result.empty() && result.back() == ',') {
    result.pop_back(); // remove trailing space if any
  }
  result += "]";
  return result;
}

inline std::string hitvec_to_string(const HitVec& hvec) {
  std::string result = "HitVec[";
  hvec.iterate_hits([&](Hit hit) {
    result += std::format("[{},{},{}],", hit.col, hit.row, hit.tot);
  });
  if (!result.empty() && result.back() == ',') {
    result.pop_back(); // remove trailing space if any
  }
  result += "]";
  return result;
}

inline void print_buffer(const std::span<const uint64_t> buf) {
  for (size_t i = 0; i < buf.size(); ++i) {
    std::cout << std::format("{}: {:016x}", i, buf[i]) << std::endl;
  }
}

}  // namespace itksw::pix::endec
