// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <cstdint>
#include <format>
#include <iomanip>
#include <iostream>
#include <span>
#include <string>

namespace itksw::pix::defs {

struct Colors {
    static constexpr const std::string RED = "\033[31m";
    static constexpr const std::string GREEN = "\033[32m";
    static constexpr const std::string YELLOW = "\033[33m";
    static constexpr const std::string BLUE = "\033[34m";
    static constexpr const std::string MAGENTA = "\033[35m";
    static constexpr const std::string CYAN = "\033[36m";
    static constexpr const std::string ORANGE = "\033[38;5;214m";
    static constexpr const std::string RESET = "\033[0m";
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
        : value_(value), width_(width), show_prefix_(showPrefix) {
    }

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

inline void print_buffer(const std::span<const uint64_t> BUFFER) {
    for (size_t i = 0; i < BUFFER.size(); ++i) {
        std::cout << std::format("{}: {:016x}", i, BUFFER[i]) << std::endl;
    }
}

}  // namespace itksw::pix::defs
