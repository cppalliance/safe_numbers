// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-13 (S1): partial_load and partial_store clamp the count in the caller's size type.
// Finding L08-F1-03; reproducer review/verdicts/L08-F1-03/min.cpp.
// Contract (simd.adoc:213): partial_load reads min(size, N) elements and zero fills the other
// lanes; partial_store writes min(size, N) lanes. The storage below holds 512 elements, so every
// access the library makes stays in bounds and the test itself has no undefined behavior.
// The count type is 8-bit, 16-bit, signed, unsigned, or wide; a negative count means no lanes.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers/simd.hpp>
#include <boost/core/lightweight_test.hpp>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <memory>

namespace simd = boost::safe_numbers::simd;
using boost::safe_numbers::u8;

constexpr std::size_t storage_size {512U};

// A contiguous range of u8 whose size() returns Size; every element starts as 0x55
template <typename Size>
struct small_range
{
    std::array<u8, storage_size> storage {};
    Size count {};

    explicit small_range(const Size n) : count {n}
    {
        storage.fill(u8{std::uint8_t{0x55U}});
    }

    auto data() noexcept -> u8* { return storage.data(); }
    auto data() const noexcept -> const u8* { return storage.data(); }
    auto size() const noexcept -> Size { return count; }
};

// A range of exactly len elements on the heap, so a read or write past them is an ASan report
template <typename Size>
struct exact_range
{
    std::unique_ptr<u8[]> buffer;
    Size count {};

    exact_range(const std::size_t len, const Size n) : buffer {new u8[len]}, count {n}
    {
        for (std::size_t i {}; i < len; ++i)
        {
            buffer[i] = u8{std::uint8_t{0x55U}};
        }
    }

    auto data() noexcept -> u8* { return buffer.get(); }
    auto data() const noexcept -> const u8* { return buffer.get(); }
    auto size() const noexcept -> Size { return count; }
};

// A contiguous iterator whose difference type is Diff
template <typename Diff>
struct narrow_iterator
{
    using value_type = u8;
    using element_type = u8;
    using difference_type = Diff;
    using reference = u8&;
    using pointer = u8*;
    using iterator_category = std::random_access_iterator_tag;
    using iterator_concept = std::contiguous_iterator_tag;

    u8* ptr {};

    constexpr narrow_iterator() = default;
    constexpr explicit narrow_iterator(u8* p) : ptr {p} {}

    constexpr auto operator*() const -> u8& { return *ptr; }
    constexpr auto operator->() const -> u8* { return ptr; }
    constexpr auto operator[](const difference_type n) const -> u8& { return ptr[n]; }
    constexpr auto operator++() -> narrow_iterator& { ++ptr; return *this; }
    constexpr auto operator++(int) -> narrow_iterator { auto t {*this}; ++ptr; return t; }
    constexpr auto operator--() -> narrow_iterator& { --ptr; return *this; }
    constexpr auto operator--(int) -> narrow_iterator { auto t {*this}; --ptr; return t; }
    constexpr auto operator+=(const difference_type n) -> narrow_iterator& { ptr += n; return *this; }
    constexpr auto operator-=(const difference_type n) -> narrow_iterator& { ptr -= n; return *this; }
    friend constexpr auto operator+(narrow_iterator it, const difference_type n) -> narrow_iterator { it += n; return it; }
    friend constexpr auto operator+(const difference_type n, narrow_iterator it) -> narrow_iterator { it += n; return it; }
    friend constexpr auto operator-(narrow_iterator it, const difference_type n) -> narrow_iterator { it -= n; return it; }
    friend constexpr auto operator-(const narrow_iterator a, const narrow_iterator b) -> difference_type
    {
        return static_cast<difference_type>(a.ptr - b.ptr);
    }
    friend constexpr auto operator==(const narrow_iterator a, const narrow_iterator b) -> bool { return a.ptr == b.ptr; }
    friend constexpr auto operator<=>(const narrow_iterator a, const narrow_iterator b) { return a.ptr <=> b.ptr; }
};

static_assert(std::contiguous_iterator<narrow_iterator<std::int8_t>>);

template <typename T>
constexpr auto fits(const int count) -> bool
{
    const auto c {static_cast<long long>(count)};
    return c >= static_cast<long long>(std::numeric_limits<T>::min()) &&
           (std::numeric_limits<T>::digits >= 63 || c <= static_cast<long long>(std::numeric_limits<T>::max()));
}

constexpr auto expected_lanes(const int count, const int lanes) -> int
{
    return count < 0 ? 0 : (count < lanes ? count : lanes);
}

constexpr int counts[] {-128, -1, 0, 1, 3, 100, 127, 128, 129, 200, 255, 256, 257, 300, 511};

template <int N, typename Size>
void check_range()
{
    using V = simd::vec<u8, N>;

    for (const auto count : counts)
    {
        if (!fits<Size>(count))
        {
            continue;
        }

        const auto expected {expected_lanes(count, N)};
        const auto n {static_cast<Size>(count)};

        // Load: lanes below expected are 0x55, every other lane is zero filled
        {
            const small_range<Size> src {n};
            const auto v {simd::partial_load<V>(src)};
            for (int i {}; i < N; ++i)
            {
                const auto lane {static_cast<unsigned>(static_cast<std::uint8_t>(v[i]))};
                BOOST_TEST_EQ(lane, i < expected ? 0x55U : 0U);
            }
        }

        // Store: elements below expected become 7, every other element keeps 0x55
        {
            small_range<Size> dst {n};
            const V v {u8{std::uint8_t{7U}}};
            simd::partial_store(v, dst);
            for (std::size_t i {}; i < storage_size; ++i)
            {
                const auto elem {static_cast<unsigned>(static_cast<std::uint8_t>(dst.storage[i]))};
                BOOST_TEST_EQ(elem, static_cast<int>(i) < expected ? 7U : 0x55U);
            }
        }

        // Exact size storage: only min(size, N) elements exist
        {
            const exact_range<Size> src {static_cast<std::size_t>(expected), n};
            const auto v {simd::partial_load<V>(src)};
            BOOST_TEST_EQ(static_cast<unsigned>(static_cast<std::uint8_t>(v[0])), expected > 0 ? 0x55U : 0U);
        }
        {
            exact_range<Size> dst {static_cast<std::size_t>(expected), n};
            const V v {u8{std::uint8_t{7U}}};
            simd::partial_store(v, dst);
            for (int i {}; i < expected; ++i)
            {
                BOOST_TEST_EQ(static_cast<unsigned>(static_cast<std::uint8_t>(dst.buffer[static_cast<std::size_t>(i)])), 7U);
            }
        }
    }
}

template <int N, typename Diff>
void check_iterator()
{
    using V = simd::vec<u8, N>;

    for (const auto count : counts)
    {
        if (!fits<Diff>(count))
        {
            continue;
        }

        const auto expected {expected_lanes(count, N)};
        const auto n {static_cast<Diff>(count)};

        {
            small_range<std::size_t> src {0U};
            const auto v {simd::partial_load<V>(narrow_iterator<Diff>{src.data()}, n)};
            for (int i {}; i < N; ++i)
            {
                const auto lane {static_cast<unsigned>(static_cast<std::uint8_t>(v[i]))};
                BOOST_TEST_EQ(lane, i < expected ? 0x55U : 0U);
            }
        }

        {
            small_range<std::size_t> dst {0U};
            const V v {u8{std::uint8_t{7U}}};
            simd::partial_store(v, narrow_iterator<Diff>{dst.data()}, n);
            for (std::size_t i {}; i < storage_size; ++i)
            {
                const auto elem {static_cast<unsigned>(static_cast<std::uint8_t>(dst.storage[i]))};
                BOOST_TEST_EQ(elem, static_cast<int>(i) < expected ? 7U : 0x55U);
            }
        }
    }
}

template <int N>
void check_width()
{
    check_range<N, std::size_t>();
    check_range<N, std::ptrdiff_t>();
    check_range<N, std::uint8_t>();
    check_range<N, std::int8_t>();
    check_range<N, std::uint16_t>();
    check_range<N, std::int16_t>();
    check_iterator<N, std::ptrdiff_t>();
    check_iterator<N, std::int8_t>();
    check_iterator<N, std::int16_t>();
}

// The clamp itself, for lane counts that wrap a 16-bit count type
static_assert(simd::impl::clamp_count(std::uint16_t{3U}, 65536) == 3, "16-bit unsigned count, 65536 lanes");
static_assert(simd::impl::clamp_count(std::uint16_t{65535U}, 65536) == 65535, "16-bit unsigned count, 65536 lanes");
static_assert(simd::impl::clamp_count(std::int16_t{3}, 32768) == 3, "16-bit signed count, 32768 lanes");
static_assert(simd::impl::clamp_count(std::int16_t{32767}, 32768) == 32767, "16-bit signed count, 32768 lanes");
static_assert(simd::impl::clamp_count(std::int16_t{-3}, 32768) == 0, "negative 16-bit count");
static_assert(simd::impl::clamp_count(std::uint8_t{3U}, 256) == 3, "8-bit unsigned count, 256 lanes");
static_assert(simd::impl::clamp_count(std::uint8_t{255U}, 256) == 255, "8-bit unsigned count, 256 lanes");
static_assert(simd::impl::clamp_count(std::int8_t{3}, 128) == 3, "8-bit signed count, 128 lanes");
static_assert(simd::impl::clamp_count(std::int8_t{127}, 128) == 127, "8-bit signed count, 128 lanes");
static_assert(simd::impl::clamp_count(std::int8_t{-128}, 128) == 0, "negative 8-bit count");
static_assert(simd::impl::clamp_count(std::size_t{1000U}, 8) == 8, "a count above the lanes clamps to the lanes");
static_assert(simd::impl::clamp_count(std::numeric_limits<std::uint64_t>::max(), 8) == 8, "largest count");
static_assert(simd::impl::clamp_count(std::numeric_limits<std::int64_t>::min(), 8) == 0, "most negative count");

int main()
{
    check_width<128>();
    check_width<256>();
    check_width<512>();

    return boost::report_errors();
}
