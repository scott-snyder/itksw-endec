// Copyright (C) 2024-2026 CERN for the benefit of the ATLAS collaboration.
// Licensed under the Apache License, version 2.0.
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "itksw/pix/defs/PrintUtils.hpp"
#include "itksw/pix/endec/BinaryTree.hpp"
#include "itksw/pix/endec/DecStreamDefs.hpp"
#include "itksw/pix/endec/intf/Errors.hpp"

namespace itksw::pix::endec {

/**
 * @brief Debug callback that prints decoded frames annotated with tokens and event callback output.
 */
class PrintDebugEventCallback {
   public:
    explicit PrintDebugEventCallback(bool use_color = true) : state_(std::make_shared<State>()) {
        state_->use_color = use_color;
    }

    void on_decode_begin(MemStreamContext context) {
        state_->data.assign(context.data.begin(), context.data.end());
        state_->frame_size = context.frame_size;
        state_->colors.assign(state_->data.size(), {});
        state_->labels.assign(state_->data.size(), {});
        state_->decoded.assign(state_->data.size(), {});
        state_->errors.assign(state_->data.size(), {});
        state_->error_marks.assign(state_->data.size(), {});
        state_->recording = true;
        state_->last_token_frame = 0;
        state_->last_token_col = 0;
    }

    void on_decode_end() {
        if (!state_->recording) {
            return;
        }
        print_recorded();
        clear();
    }

    void on_token(uint64_t token, size_t n_bits, TokenType type, MemStreamState position) {
        if (!state_->recording) {
            print_token(token, n_bits, type, position);
            return;
        }

        if (state_->frame_size == 0 || state_->data.empty()) {
            return;
        }

        size_t end = (position.index * state_->frame_size) + (state_->frame_size - position.bit);
        if (n_bits > end) {
            return;
        }
        size_t start = end - n_bits;
        size_t start_frame = start / state_->frame_size;
        size_t start_offset = start % state_->frame_size;
        size_t start_bit = state_->frame_size - 1 - start_offset;
        size_t start_col = 63 - start_bit;
        size_t print_col = display_col(start_frame, start_col);
        state_->last_token_frame = start_frame;
        state_->last_token_col = print_col;

        if (start_frame < state_->labels.size()) {
            add_token_labels(token, n_bits, type, start_frame, print_col);
        }

        for (size_t idx = start; idx < end; ++idx) {
            size_t frame_idx = idx / state_->frame_size;
            if (frame_idx >= state_->colors.size()) {
                continue;
            }
            size_t payload_offset = idx % state_->frame_size;
            size_t bit = state_->frame_size - 1 - payload_offset;
            if (bit >= state_->colors[frame_idx].size()) {
                continue;
            }
            state_->colors[frame_idx][bit] = token_color(type, idx - start);
        }
    }

    void evt_init(uint8_t tag) {
        add_decoded("evt_init(" + std::to_string(tag) + ")");
    }

    void evt_next(uint8_t tag) {
        add_decoded("evt_next(" + std::to_string(tag) + ")");
    }

    void evt_done() {
        add_decoded("evt_done()");
    }

    void add_hit(uint16_t col, uint16_t row, uint16_t tot) {
        add_decoded("(" + std::to_string(col) + "," + std::to_string(row) + "," + std::to_string(tot) + ")");
    }

    void add_hmap(uint8_t qcol, uint8_t qrow, uint16_t hmap, uint64_t tots) {
        std::ostringstream oss;
        oss << "add_hmap(" << static_cast<int>(qcol) << "," << static_cast<int>(qrow) << ",0x" << std::hex << hmap
            << ",0x" << tots << ")";
        add_decoded(oss.str());
    }

    void add_qcore(uint8_t qcol, uint8_t qrow, uint64_t qtot) {
        std::ostringstream oss;
        oss << "add_qcore(" << static_cast<int>(qcol) << "," << static_cast<int>(qrow) << ",0x" << std::hex << qtot
            << ")";
        add_decoded(oss.str());
    }

    intf::ErrorRecoveryStrategy on_error(intf::EventError error, std::optional<ErrorContext> context) {
        if (!context.has_value()) {
            std::cout << error.to_string() << '\n';
            return intf::ErrorRecoveryStrategy::CONTINUE_DECODING;
        }

        MemStreamState position = context->position;
        size_t frame = state_->recording ? position.index : current_frame();
        if (state_->recording && frame < state_->errors.size()) {
            state_->last_token_col = display_col(frame, position_col(position));
        }
        if (frame < state_->errors.size()) {
            state_->errors[frame].push_back(error.to_string());
            state_->error_marks[frame].resize(std::max(display_width(frame), state_->last_token_col + 1), false);
            state_->error_marks[frame][state_->last_token_col] = true;
        } else {
            std::cout << error.to_string() << '\n';
        }
        return intf::ErrorRecoveryStrategy::CONTINUE_DECODING;
    }

   private:
    using FrameColors = std::array<const std::string*, 64>;

    struct Label {
        size_t col;
        std::string text;
        const std::string* color;
    };

    struct State {
        std::vector<uint64_t> data;
        std::vector<FrameColors> colors;
        std::vector<std::vector<Label>> labels;
        std::vector<std::vector<std::string>> decoded;
        std::vector<std::vector<std::string>> errors;
        std::vector<std::vector<bool>> error_marks;
        size_t frame_size{0};
        size_t last_token_frame{0};
        size_t last_token_col{0};
        bool recording{false};
        bool use_color{true};
    };

    static const std::string* token_color(TokenType type, size_t offset) {
        switch (type) {
            case TokenType::TAG:
            case TokenType::INT_TAG:
                return &defs::Colors::BLUE;
            case TokenType::C_COL:
                return &defs::Colors::YELLOW;
            case TokenType::Q_ROW:
                return &defs::Colors::GREEN;
            case TokenType::HITMAP:
                return &defs::Colors::RED;
            case TokenType::TOT:
                return &defs::Colors::ORANGE;
            case TokenType::CTRL:
                return offset == 0 ? &defs::Colors::CYAN : &defs::Colors::MAGENTA;
        }
        return nullptr;
    }

    static std::string token_label(uint64_t token, size_t n_bits, TokenType type) {
        switch (type) {
            case TokenType::TAG:
                return "Tag " + std::to_string(token);
            case TokenType::INT_TAG:
                return "Tag " + std::to_string(token & 0xff);
            case TokenType::C_COL:
                return std::to_string(token) + "C";
            case TokenType::Q_ROW:
                return std::to_string(token) + "R";
            case TokenType::HITMAP:
                return hex_hitmap(token, n_bits);
            case TokenType::TOT:
                return "T" + std::to_string(token);
            case TokenType::CTRL:
                std::string ln;
                ln += ((token & 0b10) != 0 ? "L" : " ");
                ln += ((token & 0b01) != 0 ? "N" : " ");
                return ln;
        }
        return "?";
    }

    void add_token_labels(uint64_t token, size_t n_bits, TokenType type, size_t start_frame, size_t start_col) {
        if (type != TokenType::TOT) {
            state_->labels[start_frame].push_back(
                Label{.col = start_col, .text = token_label(token, n_bits, type), .color = token_color(type, 0)});
            return;
        }

        for (size_t offset = 0; offset + 4 <= n_bits; offset += 4) {
            uint64_t tot = (token >> (n_bits - offset - 4)) & 0xf;
            state_->labels[start_frame].push_back(
                Label{.col = start_col + offset, .text = std::to_string(tot) + "T", .color = token_color(type, 0)});
        }
    }

    static std::string hex_hitmap(uint64_t token, size_t n_bits) {
        uint32_t hitmap_decoded = 0;
        auto hitmap_encoded = static_cast<uint32_t>(token << (30 - n_bits));
        BinaryTreeLUT::decode(hitmap_encoded, hitmap_decoded);

        std::ostringstream oss;
        oss << defs::HexFmt(hitmap_decoded, 4);
        return oss.str();
    }

    static void print_bits(uint64_t value, size_t n_bits, const std::string* color, bool use_color) {
        if (use_color && color != nullptr) {
            std::cout << *color;
        }
        for (int bit = static_cast<int>(n_bits) - 1; bit >= 0; --bit) {
            std::cout << ((value >> bit) & 1UL);
        }
        if (use_color && color != nullptr) {
            std::cout << defs::Colors::RESET;
        }
    }

    void print_token(uint64_t token, size_t n_bits, TokenType type, MemStreamState position) const {
        std::cout << to_string(type) << " @" << position.index << ":" << position.bit << " ";
        print_bits(token, n_bits, token_color(type, 0), state_->use_color);
        std::cout << '\n';
    }

    void print_recorded() const {
        for (size_t frame_idx = 0; frame_idx < state_->data.size(); ++frame_idx) {
            print_label_line(frame_idx);
            print_data_line(frame_idx);
            print_error_line(frame_idx);
        }
    }

    void print_label_line(size_t frame_idx) const {
        size_t width = display_width(frame_idx);
        for (const auto& label : state_->labels[frame_idx]) {
            width = std::max(width, label.col + label.text.size());
        }
        std::vector<char> chars(width, ' ');
        std::vector<const std::string*> colors(width, nullptr);

        for (const auto& label : state_->labels[frame_idx]) {
            for (size_t idx = 0; idx < label.text.size() && label.col + idx < chars.size(); ++idx) {
                chars[label.col + idx] = label.text[idx];
                colors[label.col + idx] = label.color;
            }
        }

        std::cout << std::string(17, ' ');
        print_chars(chars, colors);
        std::cout << '\n';
    }

    void print_data_line(size_t frame_idx) const {
        std::cout << defs::HexFmt(state_->data[frame_idx], 16, false) << ' ';
        const std::string* active_color = nullptr;
        size_t out_col = 0;
        for (int bit = 63; bit >= 0; --bit) {
            const std::string* color = state_->colors[frame_idx][static_cast<size_t>(bit)];
            auto col = static_cast<size_t>(63 - bit);
            if (!state_->use_color && token_separator_at(frame_idx, out_col) && col != reserved_bits()) {
                std::cout << ',';
                out_col++;
            }
            if (state_->use_color && color != active_color) {
                if (active_color != nullptr) {
                    std::cout << defs::Colors::RESET;
                }
                if (color != nullptr) {
                    std::cout << *color;
                }
                active_color = color;
            }
            std::cout << ((state_->data[frame_idx] >> bit) & 1UL);
            out_col++;
            if (!state_->use_color && col + 1 == reserved_bits()) {
                std::cout << ';';
                out_col++;
            }
        }
        if (state_->use_color && active_color != nullptr) {
            std::cout << defs::Colors::RESET;
        }
        print_right_column("   |", state_->decoded[frame_idx]);
    }

    void print_error_line(size_t frame_idx) const {
        if (state_->errors[frame_idx].empty()) {
            std::cout << '\n';
        } else {
            std::cout << std::string(17, ' ');
            for (size_t col = 0; col < display_width(frame_idx); ++col) {
                bool mark = col < state_->error_marks[frame_idx].size() && state_->error_marks[frame_idx][col];
                std::cout << (mark ? '^' : ' ');
            }
            print_right_column("   !", state_->errors[frame_idx]);
        }
    }

    void print_chars(const std::vector<char>& chars, const std::vector<const std::string*>& colors) const {
        const std::string* active_color = nullptr;
        for (size_t idx = 0; idx < chars.size(); ++idx) {
            const std::string* color = colors[idx];
            if (state_->use_color && color != active_color) {
                if (active_color != nullptr) {
                    std::cout << defs::Colors::RESET;
                }
                if (color != nullptr) {
                    std::cout << *color;
                }
                active_color = color;
            }
            std::cout << chars[idx];
        }
        if (state_->use_color && active_color != nullptr) {
            std::cout << defs::Colors::RESET;
        }
    }

    void print_right_column(const std::string& marker, const std::vector<std::string>& values) const {
        std::cout << ' ' << marker << ' ';
        for (size_t idx = 0; idx < values.size(); ++idx) {
            if (idx != 0) {
                std::cout << ", ";
            }
            std::cout << values[idx];
        }
        std::cout << '\n';
    }

    bool token_separator_at(size_t frame_idx, size_t col) const {
        const auto& labels = state_->labels[frame_idx];
        return std::any_of(labels.cbegin(), labels.cend(), [col](const auto& label) { return label.col == col + 1; });
    }

    size_t reserved_bits() const {
        return 64 - state_->frame_size;
    }

    size_t comma_count_before(size_t frame_idx, size_t col) const {
        size_t result = 0;
        for (const auto& label : state_->labels[frame_idx]) {
            if (label.col <= col + result) {
                result++;
            }
        }
        return result;
    }

    size_t display_col(size_t frame_idx, size_t bit_col) const {
        if (state_->use_color) {
            return bit_col;
        }
        size_t result = bit_col;
        if (bit_col >= reserved_bits()) {
            result++;
        }
        result += comma_count_before(frame_idx, result);
        return result + 1;
    }

    size_t display_width(size_t frame_idx) const {
        if (state_->use_color) {
            return 64;
        }
        return 64 + 1 + state_->labels[frame_idx].size();
    }

    void add_decoded(const std::string& text) {
        size_t frame = current_frame();
        if (state_->recording && frame < state_->decoded.size()) {
            state_->decoded[frame].push_back(text);
        } else {
            std::cout << text << '\n';
        }
    }

    size_t current_frame() const {
        return state_->last_token_frame;
    }

    size_t position_col(MemStreamState position) const {
        if (position.bit > state_->frame_size) {
            return 0;
        }
        if (position.bit == 0) {
            return 63;
        }
        size_t payload_offset = state_->frame_size - position.bit;
        size_t bit = state_->frame_size - 1 - payload_offset;
        return 63 - bit;
    }

    void clear() {
        state_->data.clear();
        state_->colors.clear();
        state_->labels.clear();
        state_->decoded.clear();
        state_->errors.clear();
        state_->error_marks.clear();
        state_->frame_size = 0;
        state_->recording = false;
    }

    std::shared_ptr<State> state_;
};

}  // namespace itksw::pix::endec
