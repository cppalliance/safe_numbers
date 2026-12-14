// L08-F1-03: partial_load and partial_store on a contiguous range whose size() returns a type
// narrower than int (C.SIMD.LOAD.1).
//
// Documented: partial_load reads min(size, N) elements and zero fills the remaining lanes;
// partial_store writes min(size, N) lanes and nothing beyond (doc/modules/ROOT/pages/simd.adoc:213).
// The range below has 512 constructed elements and reports a size of 100 through an 8-bit
// size type; the iterator has an 8-bit difference type and is used with a count of 50. Every
// access the library makes stays inside the 512 elements, so the wrong lanes and the overwritten
// elements are observed without undefined behavior in this program.
// Prints "VIOLATION: ..." and returns 1 when a lane or an element differs from the documented one.

#include <boost/safe_numbers/simd.hpp>
#include "oracle/opaque.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <compare>
#include <cstdio>
#include <iterator>
#include <type_traits>

namespace simd = boost::safe_numbers::simd;
using boost::safe_numbers::u8;

// A user defined fixed capacity buffer whose size type is a template parameter
template <typename T, typename Size>
class buffer
{
    std::array<T, 512U> storage_ {};
    Size size_ {};

public:

    using value_type = T;
    using size_type = Size;

    buffer(const Size n, const T stale) : size_ {n}
    {
        for (std::size_t i {}; i < storage_.size(); ++i)
        {
            storage_[i] = i < static_cast<std::size_t>(n) ? T{static_cast<std::uint8_t>(i % 200U + 1U)} : stale;
        }
    }

    [[nodiscard]] auto data() noexcept -> T* { return storage_.data(); }
    [[nodiscard]] auto data() const noexcept -> const T* { return storage_.data(); }
    [[nodiscard]] auto size() const noexcept -> Size { return size_; }
    [[nodiscard]] auto raw(const std::size_t i) const noexcept -> T { return storage_[i]; }
};

// A contiguous iterator whose difference type is 8 bits wide
template <typename T>
class tiny_iterator
{
    T* p_ {};

public:

    using iterator_concept = std::contiguous_iterator_tag;
    using iterator_category = std::random_access_iterator_tag;
    using value_type = std::remove_cv_t<T>;
    using element_type = T;
    using difference_type = std::int8_t;
    using pointer = T*;
    using reference = T&;

    tiny_iterator() = default;
    explicit tiny_iterator(T* p) noexcept : p_ {p} {}

    auto operator*() const noexcept -> reference { return *p_; }
    auto operator->() const noexcept -> pointer { return p_; }
    auto operator[](const difference_type n) const noexcept -> reference { return p_[n]; }
    auto operator++() noexcept -> tiny_iterator& { ++p_; return *this; }
    auto operator++(int) noexcept -> tiny_iterator { const auto old {*this}; ++p_; return old; }
    auto operator--() noexcept -> tiny_iterator& { --p_; return *this; }
    auto operator--(int) noexcept -> tiny_iterator { const auto old {*this}; --p_; return old; }
    auto operator+=(const difference_type n) noexcept -> tiny_iterator& { p_ += n; return *this; }
    auto operator-=(const difference_type n) noexcept -> tiny_iterator& { p_ -= n; return *this; }
    friend auto operator+(const tiny_iterator it, const difference_type n) noexcept -> tiny_iterator { return tiny_iterator{it.p_ + n}; }
    friend auto operator+(const difference_type n, const tiny_iterator it) noexcept -> tiny_iterator { return tiny_iterator{it.p_ + n}; }
    friend auto operator-(const tiny_iterator it, const difference_type n) noexcept -> tiny_iterator { return tiny_iterator{it.p_ - n}; }
    friend auto operator-(const tiny_iterator lhs, const tiny_iterator rhs) noexcept -> difference_type { return static_cast<difference_type>(lhs.p_ - rhs.p_); }
    friend auto operator==(const tiny_iterator lhs, const tiny_iterator rhs) noexcept -> bool { return lhs.p_ == rhs.p_; }
    friend auto operator<=>(const tiny_iterator lhs, const tiny_iterator rhs) noexcept { return lhs.p_ <=> rhs.p_; }
};

static_assert(std::contiguous_iterator<tiny_iterator<u8>>);
static_assert(std::contiguous_iterator<tiny_iterator<const u8>>);

// The iterator and count overloads with a count of 50
template <int N>
auto check_iterator() -> int
{
    using V = simd::vec<u8, N>;
    constexpr std::int8_t count {50};
    const u8 stale {std::uint8_t{0xEE}};
    auto bad {0};

    {
        const buffer<u8, std::size_t> src {std::size_t{50}, stale};
        const auto v {simd::partial_load<V>(tiny_iterator<const u8>{src.data()}, sn::opaque(count))};
        for (int i {}; i < N; ++i)
        {
            const auto want {i < 50 ? src.raw(static_cast<std::size_t>(i)) : u8{std::uint8_t{0}}};
            if (v[i] != want)
            {
                std::printf("VIOLATION: partial_load<vec<u8, %d>>(iterator with an 8-bit difference type, 50): lane %d is %u, documented %u\n",
                            N, i, static_cast<unsigned>(static_cast<std::uint8_t>(v[i])), static_cast<unsigned>(static_cast<std::uint8_t>(want)));
                bad = 1;
                break;
            }
        }
    }

    {
        buffer<u8, std::size_t> dst {std::size_t{50}, stale};
        const V v {u8{std::uint8_t{7}}};
        simd::partial_store(v, tiny_iterator<u8>{dst.data()}, sn::opaque(count));
        for (std::size_t i {}; i < 512U; ++i)
        {
            const auto want {i < 50U ? u8{std::uint8_t{7}} : stale};
            if (dst.raw(i) != want)
            {
                std::printf("VIOLATION: partial_store(vec<u8, %d>, iterator with an 8-bit difference type, 50): element %zu is %u, documented %u (elements written beyond the count)\n",
                            N, i, static_cast<unsigned>(static_cast<std::uint8_t>(dst.raw(i))), static_cast<unsigned>(static_cast<std::uint8_t>(want)));
                bad = 1;
                break;
            }
        }
    }

    return bad;
}

// Returns 1 and prints the first differences when the documented behavior does not hold
template <int N, typename Size>
auto check(const char* size_name) -> int
{
    using V = simd::vec<u8, N>;
    constexpr std::size_t count {100U};
    const u8 stale {std::uint8_t{0xEE}};
    auto bad {0};

    // partial_load: lanes [0, 100) are the elements, lanes [100, N) are zero
    {
        const buffer<u8, Size> src {sn::opaque(static_cast<Size>(count)), stale};
        const auto v {simd::partial_load<V>(src)};
        for (int i {}; i < N; ++i)
        {
            const auto want {static_cast<std::size_t>(i) < count ? src.raw(static_cast<std::size_t>(i)) : u8{std::uint8_t{0}}};
            if (v[i] != want)
            {
                std::printf("VIOLATION: partial_load<vec<u8, %d>> of a range with size() == 100 (size type %s): lane %d is %u, documented %u\n",
                            N, size_name, i, static_cast<unsigned>(static_cast<std::uint8_t>(v[i])), static_cast<unsigned>(static_cast<std::uint8_t>(want)));
                bad = 1;
                break;
            }
        }
    }

    // partial_store: elements [0, 100) are written, elements from 100 on keep their value
    {
        buffer<u8, Size> dst {sn::opaque(static_cast<Size>(count)), stale};
        const V v {u8{std::uint8_t{7}}};
        simd::partial_store(v, dst);
        for (std::size_t i {}; i < 512U; ++i)
        {
            const auto want {i < count ? u8{std::uint8_t{7}} : stale};
            if (dst.raw(i) != want)
            {
                std::printf("VIOLATION: partial_store(vec<u8, %d>, range with size() == 100 (size type %s)): element %zu is %u, documented %u (elements written beyond size())\n",
                            N, size_name, i, static_cast<unsigned>(static_cast<std::uint8_t>(dst.raw(i))), static_cast<unsigned>(static_cast<std::uint8_t>(want)));
                bad = 1;
                break;
            }
        }
    }

    return bad;
}

int main()
{
    auto rc {0};

    // Controls: the usual size type, and an 8-bit size type with a lane count it can represent
    rc |= check<300, std::size_t>("std::size_t");
    rc |= check<200, std::uint8_t>("std::uint8_t");

    rc |= check_iterator<100>();

    // 8-bit size type, lane count above 255
    rc |= check<300, std::uint8_t>("std::uint8_t");
    rc |= check<256, std::uint8_t>("std::uint8_t");

    // 8-bit signed difference type, lane count above 127
    rc |= check_iterator<128>();
    rc |= check_iterator<200>();

    if (rc == 0)
    {
        std::printf("partial_load and partial_store used min(size, N) elements in every case\n");
    }

    return rc;
}
