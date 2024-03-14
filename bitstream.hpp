#pragma once

#include <type_traits>
#include <cstdint>
#include <cassert>

template<typename T>
class MemWrapper {
public:
    MemWrapper(T *start, std::size_t size) : _start(start), _size(size) {}
    using value_type = T;
    std::size_t size() const {
        return _size;
    }
    T& operator[](std::size_t index) {
        return _start[index];
    }
    const T& operator[](std::size_t index) const {
        return _start[index];
    }
    T* begin() {
        return _start;
    }
    T* end() {
        return _start + _size;
    }
    const T* cbegin() {
        return _start;
    }
    const T* cend() {
        return _start + _size;
    }

private:
    T *_start;
    std::size_t _size;
};

namespace utils {
    template<typename T>
    [[gnu::always_inline]] static inline constexpr T
    bit_extract(T value, std::size_t start, std::size_t len) requires(std::is_unsigned_v<T>) {
        T result;
        result = (value >> start) & ((T(1) << len) - 1);
        return result;
    }

    template<typename T>
    [[gnu::always_inline]] static inline constexpr void
    bit_insert(T value, T &dst, std::size_t start, std::size_t len) requires(std::is_unsigned_v<T>) {
        T extracted_bits = bit_extract(value, 0, len);
        T mask = ((T(1) << len) - 1) << start;
        dst &= ~(mask);
        dst |= (extracted_bits << start);
    }
}

template<class T> concept UnsignedArray =
(sizeof(typename T::value_type) == 8 ||
 sizeof(typename T::value_type) == 4) &&
 std::unsigned_integral<typename T::value_type> &&
requires(T a, std::size_t b) {
    {a.size()} -> std::same_as<std::size_t>;
    {a[b]};
};


template<class T> concept UnsignedVector =
(sizeof(typename T::value_type) == 8  ||
sizeof(typename T::value_type) == 4) &&
std::unsigned_integral<typename T::value_type> &&
requires(T a, T::value_type b, std::size_t c) {
    {a.size()} -> std::same_as<std::size_t>;
    {a.push_back(b)} -> std::same_as<void>;
    {a[c]};
};

template<typename Buffer, std::size_t Offset> requires UnsignedVector<Buffer> || UnsignedArray<Buffer>
struct BitStreamReader {
    using value_type = typename Buffer::value_type;
    using buffer_type = Buffer;
    static constexpr std::size_t nBits = sizeof(value_type) * 8;
    static constexpr std::size_t bitLength = nBits - Offset;
    explicit BitStreamReader(Buffer const &data) :
            data(data),
            size((data.size()) * nBits) {}

    [[gnu::always_inline]] uint64_t first_word() const {
        return data[0];
    }

    [[gnu::always_inline]] std::size_t left() const {
        return(_index > size) ? 0 :  size - _index;
    }

    [[gnu::always_inline]] std::size_t index() const {
        return _index;
    }

    [[gnu::always_inline]] bool set(std::size_t N) {
        if (N >= size) return false;
        _index = N;
        return true;
    }

    [[gnu::always_inline]] inline bool fetch(value_type &value, std::size_t N) {
        if (_index + N > size) return false;
        auto i_word = _index / nBits;
        auto i_bit = _index % nBits;
        auto left = bitLength - i_bit;
        if (N <= left) {
            value = utils::bit_extract(data[i_word], bitLength - i_bit - N, N);
            _index += N;
            return true;
        }
        auto w2 = N - left;
        auto word_1 = utils::bit_extract(data[i_word], bitLength - i_bit - left, left);
        auto word_2 = utils::bit_extract(data[i_word + 1], bitLength - w2, w2);
        value = word_2 | (word_1 << w2);
        _index += (N + Offset);
        return true;
    }

    [[gnu::always_inline]] inline bool prefetch(value_type &value, std::size_t N) {
        if (_index + N > size) return false;
        auto i_word = _index / nBits;
        auto i_bit = _index % nBits;
        auto left = bitLength - i_bit;
        if (N <= left) {
            value = utils::bit_extract(data[i_word], bitLength - i_bit - N, N);
            return true;
        }
        auto w2 = N - left;
        auto word_1 = utils::bit_extract(data[i_word], bitLength - i_bit - left, left);
        auto word_2 = utils::bit_extract(data[i_word + 1], bitLength - w2, w2);
        value = word_2 | (word_1 << w2);
        return true;
    }

    [[gnu::always_inline]] inline bool advance(std::size_t const N) {
        auto i_bit = _index % nBits;
        auto left = bitLength - i_bit;
        if (N <= left) _index += N;
        else _index += (N + Offset);
        return true;
    }

    Buffer const  &data;
    std::size_t _index{Offset};
    const std::size_t size;
};


template<typename Buffer> requires
UnsignedArray<Buffer> || UnsignedVector<Buffer>
struct BitStreamWriter {
    using value_type = typename Buffer::value_type;
    using buffer_type = Buffer;
    static constexpr std::size_t nBits = sizeof(value_type) * 8;
    static constexpr bool has_push_back() {
        return UnsignedVector<Buffer>;
    }
    explicit BitStreamWriter(Buffer &data, std::size_t offset = 0) :
            data(data),
            _size((data.size()) * nBits),
            _offset(offset), _index(offset), bitLength(nBits - _offset) {}

    [[gnu::always_inline]] std::size_t left() const {
        return size() - _index;
    }

    [[gnu::always_inline]] inline bool write(value_type value, std::size_t N) {
        if constexpr(has_push_back()) {
            data.push_back(0);
        } else {
            if (_index + N > size()) return false;
        }
        auto i_word = _index / nBits;
        auto i_bit = _index % nBits;
        auto left = bitLength - i_bit;
        if (N <= left) {
            utils::bit_insert(value, data[i_word], bitLength - i_bit - N, N);
            _index += N;
            return true;
        }
        auto w2 = N - left;
        auto word_1 = value >> w2;
        auto word_2 = value;
        utils::bit_insert(word_1, data[i_word], bitLength - i_bit - left, left);
        utils::bit_insert(word_2, data[i_word + 1], bitLength - w2, w2);
        _index += (N + _offset);
        return true;
    }

    [[gnu::always_inline]] inline void setHeaders(uint32_t value ) {
        value_type mask = ((value_type(1) << _offset) - 1) << (nBits - _offset);
        for (int i = 0; i < _index / nBits; i++) {
            data[i] &= ~mask;
            data[i] |= value & ((1 << _offset) - 1);
        }
    }

    std::size_t constexpr size() {
        return _size;
    }

    std::size_t index() const {
        return _index / nBits;
    }
    Buffer &data;
    const std::size_t _size;
    const std::size_t _offset;
    std::size_t _index;
    std::size_t bitLength;
};

using BitStreamArrayWriter = BitStreamWriter<std::array<uint64_t, 1<<18>>;
using BitStreamMemWrapper = BitStreamWriter<MemWrapper<uint64_t>>;

