#pragma once

#include <array>
#include <cstdint>
#include <tuple>

namespace itksw::pix::endec {
namespace detail {

/**
 * @brief Class for encoding and decoding according to the binary tree hitmap compression implemented in
 * RD53B/RD53C
 *
 * @tparam use_lut Generate a lookup table at compile time
 */
template <bool use_lut = true>
class BinaryTreeLUT {
   public:
    BinaryTreeLUT() = default;

    ~BinaryTreeLUT() = default;

    static constexpr uint32_t LUT_LEN = 16;

    static constexpr uint32_t encode(uint32_t decoded, uint32_t& encoded) {
        if constexpr (use_lut) {
            uint64_t lut_result = lut_encode[decoded & 0xffff];
            encoded = static_cast<uint32_t>(lut_result & 0xffffffff);
            return static_cast<uint32_t>(lut_result >> 32);
        } else {
            return encode_(decoded, encoded);
        }
    }

    [[gnu::always_inline]] static constexpr uint32_t decode(uint32_t encoded, uint32_t& decoded) {
        if constexpr (use_lut) {
            auto enc_masked = encoded & 0x3fffffff;
            auto [dec_top, off_top, len_top] = lut_top[enc_masked >> (30 - LUT_LEN)];
            uint32_t hitmap = dec_top;
            decoded = hitmap;
            if (off_top == 0xff) {
                return len_top;
            }
            auto enc_bottom = (enc_masked >> off_top) & 0x3fff;
            auto [hitmap2, length2] = lut_bottom[enc_bottom];
            decoded &= 0xff;
            decoded |= uint16_t(hitmap2) << 8;
            return len_top + length2;
        } else {
            return decode_(encoded, decoded);
        }
    }

   private:
    using HitLutEntry = std::pair<uint8_t, uint8_t>;
    using HitLutRow = std::array<HitLutEntry, 16>;
    using HitLutType = std::array<HitLutRow, 1 << 16>;
    static constexpr auto create_hit_lut_length() {
        std::array<uint8_t, 1 << 16> result{};
        for (uint32_t i = 0; i < (1 << 16); i++) {
            result[i] = std::popcount(i);
        }
        return result;
    }
    static constexpr auto create_hit_lut() {
        HitLutType result{};
        for (uint32_t hitmap = 0; hitmap < (1 << 16); ++hitmap) {
            int index{};
            for (uint8_t bit = 0; bit < 16; ++bit) {
                if ((hitmap & (1 << bit)) == 0) {
                    continue;
                }
                result[hitmap][index++] = {bit % 8, bit / 8};
            }
        }
        return result;
    }

   public:
    static inline HitLutType hit_lut{create_hit_lut()};  // NOLINT(bugprone-throwing-static-initialization)
    static inline std::array<uint8_t, (1 << 16)> hit_lut_length{
        create_hit_lut_length()};  // NOLINT(bugprone-throwing-static-initialization)

   private:
    using LUT1_entry = std::tuple<uint16_t, uint8_t, uint8_t>;
    using LUT2_entry = std::tuple<uint8_t, uint8_t>;
    using LUT1_type = std::conditional_t<use_lut, std::array<LUT1_entry, 1 << LUT_LEN>, void*>;
    using LUT2_type = std::conditional_t<use_lut, std::array<LUT2_entry, 1 << (30 - LUT_LEN)>, void*>;
    using LUT_ENCODE_type = std::conditional_t<use_lut, std::array<uint64_t, (1 << 16)>, void*>;

    static constexpr auto create_lut_top() {
        LUT1_type lut;
        for (uint32_t i = 0; i < (1 << LUT_LEN); i++) {
            uint32_t decoded{};
            auto length = decode_(i << (30 - LUT_LEN), decoded);
            uint32_t offset = 0xff;
            if (length > 16) {
                uint32_t shift = decoded & 0xff;
                uint32_t encoded;
                length = encode_(shift, encoded);
                offset = 16 - length;
            }
            lut[i] = {decoded & 0xffff, offset & 0xff, length & 0xff};
        }
        return lut;
    };

   public:
    static inline LUT1_type lut_top{create_lut_top()};  // NOLINT(bugprone-throwing-static-initialization)

   private:
    static constexpr auto create_lut_bottom() {
        LUT2_type lut;
        for (uint32_t i = 0; i < 1 << (30 - LUT_LEN); i++) {
            uint32_t decoded{};
            auto length = decode_bottom(i << LUT_LEN, decoded);
            lut[i] = {decoded >> 8, length};
        }
        return lut;
    }

   public:
    static inline LUT2_type lut_bottom{create_lut_bottom()};  // NOLINT(bugprone-throwing-static-initialization)

   private:
    static constexpr auto create_lut_encode() {
        LUT_ENCODE_type lut;
        lut[0] = 0;
        for (uint32_t i = 1; i < 1 << 16; i++) {
            uint32_t encoded;
            uint64_t len = encode_(i, encoded);
            lut[i] = encoded | (len << 32);
        }
        return lut;
    }

    static inline LUT_ENCODE_type lut_encode{create_lut_encode()};  // NOLINT(bugprone-throwing-static-initialization)

    static constexpr uint32_t encode_(uint32_t decoded, uint32_t& encoded) {  // NOLINT(readability-identifier-naming)
        std::array<uint32_t, 8> b{};
        for (int i = 0; i < 8; i++) {
            b[i] = ((decoded >> (2 * i)) & 0x1) << 1 | ((decoded >> (2 * i + 1)) & 0x1);
        }
        auto one_bit = [](uint32_t value) -> uint32_t { return value != 0 ? 1 : 0; };
        uint32_t s1 = (one_bit(b[0] | b[1] | b[2] | b[3]) << 1) | one_bit(b[4] | b[5] | b[6] | b[7]);
        uint32_t s2t = (one_bit(b[0] | b[1]) << 1) | one_bit(b[2] | b[3]);
        uint32_t s2b = (one_bit(b[4] | b[5]) << 1) | one_bit(b[6] | b[7]);
        uint32_t s3tl = (one_bit(b[0]) << 1) | one_bit(b[1]);
        uint32_t s3tr = (one_bit(b[2]) << 1) | one_bit(b[3]);
        uint32_t s3bl = (one_bit(b[4]) << 1) | one_bit(b[5]);
        uint32_t s3br = (one_bit(b[6]) << 1) | one_bit(b[7]);

        uint32_t pos = 0;
        encoded = 0;

        auto write_two = [&](uint32_t src) {
            if (src == 0b01) {
                encoded |= 0b0 << (28 - pos);
                pos++;
            } else {
                encoded |= (src & 0x3) << (28 - pos);
                pos += 2;
            }
        };
        for (auto val : {s1, s2t, s3tl, s3tr, b[0], b[1], b[2], b[3], s2b, s3bl, s3br, b[4], b[5], b[6], b[7]}) {
            if (val) {
                write_two(val);
            }
        }
        return pos;
    }

    [[gnu::always_inline]] static constexpr uint32_t decode_(
        uint32_t encoded, uint32_t& decoded) {  // NOLINT(readability-identifier-naming)
        return decode_impl_<true>(encoded, decoded);
    }

    template <bool decode_all = true>
    [[gnu::always_inline]] static constexpr uint32_t decode_impl_(
        uint32_t encoded, uint32_t& decoded) {  // NOLINT(readability-identifier-naming)
        uint32_t pos{};
        uint32_t s1{};
        uint32_t s2t{};
        uint32_t s3tl{};
        uint32_t s3tr{};
        uint32_t s2b{};
        uint32_t s3bl{};
        uint32_t s3br{};
        std::array<uint32_t, 8> b{};

        auto read_two = [&](uint32_t& dst) {
            uint32_t val = (encoded >> (28 - pos)) & 0x3;
            if (val == 0b00 or val == 0b01) {
                dst = 0b01;
                pos++;
            } else {
                dst = val;
                pos += 2;
            }
        };

        auto read = [&](uint32_t branch, uint32_t index) {
            auto& left = b[index];
            auto& right = b[index + 1];
            switch (branch & 3) {
                case 0b10:
                    read_two(left);
                    break;
                case 0b01:
                    read_two(right);
                    break;
                case 0b11:
                    read_two(left);
                    read_two(right);
                    break;
            }
        };

        auto read_bottom = [&]() {
            read_two(s2b);
            switch (s2b & 3) {
                case 0b10:
                    read_two(s3bl);
                    read(s3bl, 4);
                    break;
                case 0b01:
                    read_two(s3br);
                    read(s3br, 6);
                    break;
                case 0b11:
                    read_two(s3bl);
                    read_two(s3br);
                    read(s3bl, 4);
                    read(s3br, 6);
                    break;
            }
        };

        auto read_all = [&] {
            read_two(s1);
            switch (s1 & 3) {
                case 0b10:
                    read_two(s2t);
                    switch (s2t & 3) {
                        case 0b10:
                            read_two(s3tl);
                            read(s3tl, 0);
                            break;
                        case 0b01:
                            read_two(s3tr);
                            read(s3tr, 2);
                            break;
                        case 0b11:
                            read_two(s3tl);
                            read_two(s3tr);
                            read(s3tl, 0);
                            read(s3tr, 2);
                            break;
                    }
                    break;
                case 0b01:
                    read_bottom();
                    break;
                case 0b11:
                    read_two(s2t);
                    switch (s2t & 3) {
                        case 0b10:
                            read_two(s3tl);
                            read(s3tl, 0);
                            break;
                        case 0b01:
                            read_two(s3tr);
                            read(s3tr, 2);
                            break;
                        case 0b11:
                            read_two(s3tl);
                            read_two(s3tr);
                            read(s3tl, 0);
                            read(s3tr, 2);
                            break;
                    }
                    read_bottom();
            }
        };

        if constexpr (decode_all) {
            read_all();
        } else {
            read_bottom();
        }

        decoded = 0;
        for (int i = 0; i < 8; i++) {
            decoded |= ((b[i] >> 1) & 0x1) << (i * 2);
            decoded |= ((b[i] >> 0) & 0x1) << ((i * 2) + 1);
        }
        return pos;
    }

    static constexpr uint32_t decode_bottom(uint32_t encoded, uint32_t& decoded) {
        return decode_impl_<false>(encoded, decoded);
    }
};
}  // namespace detail
using BinaryTreeLUT = detail::BinaryTreeLUT<true>;
using BinaryTreeNoLUT = detail::BinaryTreeLUT<false>;
}  // namespace itksw::pix::endec
