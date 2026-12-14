// L08-F1-03, iterator half, validator's own reproducer (no harness headers).
//
// partial_load<V>(first, n) and partial_store(v, first, n) with a contiguous iterator whose
// difference type is signed char, n == 3 and N == 128. Documented: min(n, N) == 3 elements.
// The storage holds 128 elements, so every access the library makes is in bounds.
// Returns 1 and prints "VIOLATION: ..." when the documented behavior does not hold.

#include <boost/safe_numbers/simd.hpp>

#include <array>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <type_traits>

namespace simd = boost::safe_numbers::simd;
using boost::safe_numbers::u8;

// A contiguous iterator over T with difference type D
template <typename T, typename D>
struct narrow_iter
{
    using iterator_concept = std::contiguous_iterator_tag;
    using iterator_category = std::random_access_iterator_tag;
    using value_type = std::remove_cv_t<T>;
    using element_type = T;
    using difference_type = D;

    T* p {};

    auto operator*() const noexcept -> T& { return *p; }
    auto operator->() const noexcept -> T* { return p; }
    auto operator[](const D n) const noexcept -> T& { return p[n]; }
    auto operator++() noexcept -> narrow_iter& { ++p; return *this; }
    auto operator++(int) noexcept -> narrow_iter { auto t {*this}; ++p; return t; }
    auto operator--() noexcept -> narrow_iter& { --p; return *this; }
    auto operator--(int) noexcept -> narrow_iter { auto t {*this}; --p; return t; }
    auto operator+=(const D n) noexcept -> narrow_iter& { p += n; return *this; }
    auto operator-=(const D n) noexcept -> narrow_iter& { p -= n; return *this; }
    friend auto operator+(const narrow_iter a, const D n) noexcept -> narrow_iter { return narrow_iter{a.p + n}; }
    friend auto operator+(const D n, const narrow_iter a) noexcept -> narrow_iter { return narrow_iter{a.p + n}; }
    friend auto operator-(const narrow_iter a, const D n) noexcept -> narrow_iter { return narrow_iter{a.p - n}; }
    friend auto operator-(const narrow_iter a, const narrow_iter b) noexcept -> D { return static_cast<D>(a.p - b.p); }
    friend auto operator==(const narrow_iter a, const narrow_iter b) noexcept -> bool { return a.p == b.p; }
    friend auto operator<=>(const narrow_iter a, const narrow_iter b) noexcept { return a.p <=> b.p; }
};

static_assert(std::contiguous_iterator<narrow_iter<u8, signed char>>);
static_assert(std::contiguous_iterator<narrow_iter<const u8, signed char>>);
static_assert(std::contiguous_iterator<narrow_iter<u8, std::ptrdiff_t>>);

template <typename D>
auto run(const char* const name) -> int
{
    using V = simd::vec<u8, 128>;
    auto bad {0};

    {
        std::array<u8, 128U> src {};
        src.fill(u8{std::uint8_t{0x55}});
        const auto v {simd::partial_load<V>(narrow_iter<const u8, D>{src.data()}, D{3})};
        const auto lane2 {static_cast<unsigned>(static_cast<std::uint8_t>(v[2]))};
        const auto lane3 {static_cast<unsigned>(static_cast<std::uint8_t>(v[3]))};
        const auto lane127 {static_cast<unsigned>(static_cast<std::uint8_t>(v[127]))};
        if (lane2 != 0x55U || lane3 != 0U || lane127 != 0U)
        {
            std::printf("VIOLATION: %s: partial_load lanes 2, 3, 127 are %u, %u, %u; documented 85, 0, 0\n",
                        name, lane2, lane3, lane127);
            bad = 1;
        }
    }

    {
        std::array<u8, 128U> dst {};
        dst.fill(u8{std::uint8_t{0x55}});
        const V v {u8{std::uint8_t{7}}};
        simd::partial_store(v, narrow_iter<u8, D>{dst.data()}, D{3});
        const auto elem2 {static_cast<unsigned>(static_cast<std::uint8_t>(dst[2]))};
        const auto elem3 {static_cast<unsigned>(static_cast<std::uint8_t>(dst[3]))};
        const auto elem127 {static_cast<unsigned>(static_cast<std::uint8_t>(dst[127]))};
        if (elem2 != 7U || elem3 != 0x55U || elem127 != 0x55U)
        {
            std::printf("VIOLATION: %s: partial_store elements 2, 3, 127 are %u, %u, %u; documented 7, 85, 85\n",
                        name, elem2, elem3, elem127);
            bad = 1;
        }
    }

    return bad;
}

int main()
{
    // Control: identical iterator, std::ptrdiff_t difference type
    if (run<std::ptrdiff_t>("ptrdiff_t difference type") != 0)
    {
        std::printf("control failed: the test itself is wrong\n");
        return 2;
    }

    const auto rc {run<signed char>("signed char difference type")};
    if (rc == 0)
    {
        std::printf("ok: min(n, N) elements used\n");
    }

    return rc;
}
