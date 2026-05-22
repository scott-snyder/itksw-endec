#pragma once

#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include <format>

#include "itksw/pix/endec/DecStreamDefs.hpp"
#include "itksw/pix/ds/HitMap.hpp"
#include "itksw/pix/ds/HitVec.hpp"
#include "itksw/pix/endec/intf/options.hpp"
#include "itksw/pix/endec/intf/outcallback.hpp"

namespace itksw::pix::endec {
/**
 * @brief A utility class for printing the different tokens of an ITkPix stream for debugging.
 *
 * @tparam enable Whether debugging output is enabled.
 */
template <bool enable>
struct print {
    void tag(uint64_t value) {
        if constexpr (!enable) return;
        std::cout << BLUE;
        bits(value, 8);
        std::cout << "(" << value << ")" << RESET;
    }
    void internal_tag(uint64_t value) {
        if constexpr (!enable) return;
        std::cout << BLUE;
        bits(value, 11);
        std::cout << "(" << value << ")" << RESET;
    }

    void ccol(uint64_t value) {
        if constexpr (!enable) return;
        std::cout << YELLOW;
        bits(value, 6);
        std::cout << "(" << value << ")" << RESET;
    }
    void qrow(uint64_t value) {
        if constexpr (!enable) return;
        std::cout << GREEN;
        bits(value, 8);
        std::cout << "(" << value << ")" << RESET;
    }
    void hitmap(uint64_t value, size_t length, uint64_t decoded) {
        if constexpr (!enable) return;
        std::cout << RED;
        bits(value, length);
        std::cout << "(";
        bits(decoded, 16);
        std::cout << ")";
        std::cout << RESET;
    }
    void tot(uint64_t value, size_t length) {
        if constexpr (!enable) return;
        std::cout << ORANGE;
        bits(value, length * 4);
        std::cout << "(";
        for (int i = 0; i < length; i++) {
            std::cout << (value >> (i * 4) & 0xf);
            if (i != length - 1) {
                std::cout << ",";
            }
        }
        std::cout << ")" << RESET;
    }
    void ctrl(uint64_t value) {
        if constexpr (!enable) return;
        std::cout << CYAN;
        bits(value >> 1, 1);
        std::cout << MAGENTA;
        bits(value & 1, 1);
        std::cout << RESET;
    }
    void bits(uint64_t value, size_t length) {
        if constexpr (!enable) return;
        for (int i = length - 1; i >= 0; --i) {
            std::cout << ((value >> i) & 1);
        }
    }

private:
    static inline const std::string RED = "\033[31m";
    static inline const std::string GREEN = "\033[32m";
    static inline const std::string YELLOW = "\033[33m";
    static inline const std::string BLUE = "\033[34m";
    static inline const std::string MAGENTA = "\033[35m";
    static inline const std::string CYAN = "\033[36m";
    static inline const std::string RESET = "\033[0m";
    const std::string ORANGE = "\033[38;5;214m";
};

/**
 * @brief Helper class to write hex numbers C++ style (using <<)
 *
 * @tparam T The type of the value to be written
 */
template <typename T>
class HexFmt {
public:
    // Constructor allows optional width and prefix toggle
    /**
     * @brief Construct a new HexFmt object which will write the hex rep. of the given value
     *
     * @param value The value to be written
     * @param width The width to be padded to
     * @param showPrefix Show the '0x' prefix
     */
    explicit HexFmt(T value, int width = sizeof(T) * 2, bool showPrefix = false)
        : value_(value), width_(width), show_prefix_(showPrefix) {}

    /**
     * @brief Writes the formatted value to a stream
     */
    friend std::ostream& operator<<(std::ostream& os, const HexFmt& hf) {
        std::ios old_state(nullptr);
        old_state.copyfmt(os);  // save current formatting

        // write value
        os << std::hex << std::setfill('0') << std::setw(hf.width_);
        if (hf.show_prefix_) os << std::showbase << std::internal;
        os << hf.value_;

        os.copyfmt(old_state);  // restore formatting
        return os;
    }

private:
    T value_;
    int width_;
    bool show_prefix_;
};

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

inline std::string hitmap_to_string(const ds::HitMap& hmap) {
    std::string result = "HitMap[";
    hmap.iterate_hits([&](ds::Hit hit) {
        result += std::format("[{},{},{}],", hit.col, hit.row, hit.tot);
    });
    if (!result.empty() && result.back() == ',') {
        result.pop_back(); // remove trailing space if any
    }
    result += "]";
    return result;
}

inline std::string hitvec_to_string(const ds::HitVec& hvec) {
    std::string result = "HitVec[";
    hvec.iterate_hits([&](ds::Hit hit) {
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
