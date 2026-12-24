// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_DETAIL_SIMD_ARRAY_BACKEND_HPP
#define BOOST_SAFE_NUMBERS_DETAIL_SIMD_ARRAY_BACKEND_HPP

#include <boost/safe_numbers/detail/simd/config.hpp>

#ifndef BOOST_SAFE_NUMBERS_HAS_STD_SIMD

// Portable fallback with the subset of the std::simd::basic_vec surface that the
// wrapper uses. Every lane operation is expanded over the lanes at compile time, so
// even at -O2 the optimizers see straight-line code they can vectorize, and no lane
// operation is ever undefined behavior.

namespace boost::safe_numbers::detail::simd_impl {

template <std::size_t Bytes>
struct mask_lane;

template <>
struct mask_lane<1U> { using type = std::uint8_t; };

template <>
struct mask_lane<2U> { using type = std::uint16_t; };

template <>
struct mask_lane<4U> { using type = std::uint32_t; };

template <>
struct mask_lane<8U> { using type = std::uint64_t; };

// Unsigned type at least as wide as unsigned int, so lane arithmetic never promotes to int
template <typename B>
using wrap_type_t = std::conditional_t<(sizeof(B) <= sizeof(unsigned)), unsigned, std::uint64_t>;

// Floating point lanes compute in their own type, where every operation is defined
template <typename B>
using lane_arith_t = std::conditional_t<std::is_floating_point_v<B>, B, wrap_type_t<B>>;

// MSVC for ARM64 at /O2 crashes (C1001) on some expanded lane forms and miscompiles
// others (seen on 19.51 and 19.52), so the affected operations use a form it gets right
#if defined(_MSC_VER) && !defined(__clang__) && defined(_M_ARM64)
inline constexpr bool msvc_arm64_workarounds {true};
#else
inline constexpr bool msvc_arm64_workarounds {false};
#endif

// MSVC 14.52 for x86 at /O2 turns the mask of x < 0 on signed bytes into sar r8, 7 and may
// then copy it into esp or ebp, so the function loses its stack
#if defined(_MSC_VER) && !defined(__clang__) && defined(_M_IX86)
inline constexpr bool msvc_x86_workarounds {true};
#else
inline constexpr bool msvc_x86_workarounds {false};
#endif

// Builds the array {f(0), f(1), ..., f(N - 1)}
template <typename R, std::size_t N, typename F>
constexpr auto make_lanes(F f) -> std::array<R, N>
{
    return [&f]<std::size_t... I>(std::index_sequence<I...>)
    {
        return std::array<R, N>{{static_cast<R>(f(I))...}};
    }(std::make_index_sequence<N>{});
}

struct raw_lanes_t {};

inline constexpr raw_lanes_t raw_lanes {};

template <std::size_t Bytes, int N>
class array_mask
{
public:

    using lane_type = typename mask_lane<Bytes>::type;
    using value_type = bool;
    using lanes_type = std::array<lane_type, static_cast<std::size_t>(N)>;

    static constexpr std::integral_constant<int, N> size {};

    // Every lane holds all zeros or all ones, like a hardware vector mask
    static constexpr auto lane_of(const bool b) noexcept -> lane_type
    {
        using acc_type = wrap_type_t<lane_type>;
        return static_cast<lane_type>(acc_type{0} - static_cast<acc_type>(b));
    }

private:

    static constexpr auto lanes {static_cast<std::size_t>(N)};

    // Win32 stack slots are 4-byte aligned. /O2 emits aligned SSE moves for these
    // arrays, which fault unless the object itself requires 16-byte alignment.
#if defined(_MSC_VER) && !defined(__clang__) && defined(_M_IX86)
    alignas(16) lanes_type lanes_ {};
#else
    lanes_type lanes_ {};
#endif

public:

    constexpr array_mask() noexcept = default;

    explicit constexpr array_mask(const bool b) noexcept
        : lanes_ {make_lanes<lane_type, lanes>([b](std::size_t) { return lane_of(b); })} {}

    constexpr array_mask(raw_lanes_t, const lanes_type& init) noexcept : lanes_ {init} {}

    // Explicit, as in C++26 [simd.mask.ctor]
    template <std::size_t OtherBytes>
    explicit constexpr array_mask(const array_mask<OtherBytes, N>& other) noexcept
        : lanes_ {make_lanes<lane_type, lanes>([&other](const std::size_t i) { return lane_of(other.raw()[i] != 0U); })} {}

    [[nodiscard]] constexpr auto raw() const noexcept -> const lanes_type& { return lanes_; }

    [[nodiscard]] constexpr auto operator[](const int i) const noexcept -> bool
    {
        return lanes_[static_cast<std::size_t>(i)] != 0U;
    }

    friend constexpr auto operator!(const array_mask& m) noexcept -> array_mask
    {
        return array_mask{raw_lanes, make_lanes<lane_type, lanes>([&m](const std::size_t i) { return ~m.lanes_[i]; })};
    }

    friend constexpr auto operator&(const array_mask& lhs, const array_mask& rhs) noexcept -> array_mask
    {
        return array_mask{raw_lanes, make_lanes<lane_type, lanes>([&](const std::size_t i) { return lhs.lanes_[i] & rhs.lanes_[i]; })};
    }

    friend constexpr auto operator|(const array_mask& lhs, const array_mask& rhs) noexcept -> array_mask
    {
        return array_mask{raw_lanes, make_lanes<lane_type, lanes>([&](const std::size_t i) { return lhs.lanes_[i] | rhs.lanes_[i]; })};
    }

    friend constexpr auto operator^(const array_mask& lhs, const array_mask& rhs) noexcept -> array_mask
    {
        return array_mask{raw_lanes, make_lanes<lane_type, lanes>([&](const std::size_t i) { return lhs.lanes_[i] ^ rhs.lanes_[i]; })};
    }

    friend constexpr auto operator&&(const array_mask& lhs, const array_mask& rhs) noexcept -> array_mask
    {
        return lhs & rhs;
    }

    friend constexpr auto operator||(const array_mask& lhs, const array_mask& rhs) noexcept -> array_mask
    {
        return lhs | rhs;
    }

    friend constexpr auto operator==(const array_mask& lhs, const array_mask& rhs) noexcept -> array_mask
    {
        return !(lhs ^ rhs);
    }

    friend constexpr auto operator!=(const array_mask& lhs, const array_mask& rhs) noexcept -> array_mask
    {
        return lhs ^ rhs;
    }
};

// Mask reductions. These live in the mask's namespace so that unqualified calls
// find them by ADL, exactly as std::simd masks find the std::simd overloads.
// The lanes are folded as unsigned integers at compile time: bool OR reductions
// and rolled loops do not reliably vectorize.

namespace impl {

template <typename Acc, typename Lanes, std::size_t... I>
constexpr auto or_lanes(const Lanes& lanes, std::index_sequence<I...>) noexcept -> Acc
{
    return static_cast<Acc>((static_cast<Acc>(lanes[I]) | ...));
}

template <typename Acc, typename Lanes, std::size_t... I>
constexpr auto and_lanes(const Lanes& lanes, std::index_sequence<I...>) noexcept -> Acc
{
    return static_cast<Acc>((static_cast<Acc>(lanes[I]) & ...));
}

template <typename Lanes, std::size_t... I>
constexpr auto count_lanes(const Lanes& lanes, std::index_sequence<I...>) noexcept -> unsigned
{
    return (static_cast<unsigned>(lanes[I] & 1U) + ...);
}

} // namespace impl

template <std::size_t Bytes, int N>
[[nodiscard]] constexpr auto any_of(const array_mask<Bytes, N>& m) noexcept -> bool
{
    // MSVC ARM64 fuses the fold with the compare that built m and reloads 16-bit lanes as 32 bits
    if constexpr (msvc_arm64_workarounds)
    {
        auto res {false};
        for (int i {}; i < N; ++i)
        {
            res = res || m[i];
        }

        return res;
    }
    else
    {
        using acc_type = wrap_type_t<typename array_mask<Bytes, N>::lane_type>;
        return impl::or_lanes<acc_type>(m.raw(), std::make_index_sequence<static_cast<std::size_t>(N)>{}) != 0U;
    }
}

template <std::size_t Bytes, int N>
[[nodiscard]] constexpr auto all_of(const array_mask<Bytes, N>& m) noexcept -> bool
{
    // See any_of
    if constexpr (msvc_arm64_workarounds)
    {
        auto res {true};
        for (int i {}; i < N; ++i)
        {
            res = res && m[i];
        }

        return res;
    }
    else
    {
        using acc_type = wrap_type_t<typename array_mask<Bytes, N>::lane_type>;
        return impl::and_lanes<acc_type>(m.raw(), std::make_index_sequence<static_cast<std::size_t>(N)>{}) != 0U;
    }
}

template <std::size_t Bytes, int N>
[[nodiscard]] constexpr auto none_of(const array_mask<Bytes, N>& m) noexcept -> bool
{
    return !any_of(m);
}

template <std::size_t Bytes, int N>
[[nodiscard]] constexpr auto reduce_count(const array_mask<Bytes, N>& m) noexcept -> int
{
    return static_cast<int>(impl::count_lanes(m.raw(), std::make_index_sequence<static_cast<std::size_t>(N)>{}));
}

// Precondition: any_of(m)
template <std::size_t Bytes, int N>
[[nodiscard]] constexpr auto reduce_min_index(const array_mask<Bytes, N>& m) noexcept -> int
{
    for (int i {}; i < N; ++i)
    {
        if (m[i])
        {
            return i;
        }
    }

    return N;
}

// Precondition: any_of(m)
template <std::size_t Bytes, int N>
[[nodiscard]] constexpr auto reduce_max_index(const array_mask<Bytes, N>& m) noexcept -> int
{
    for (int i {N - 1}; i >= 0; --i)
    {
        if (m[i])
        {
            return i;
        }
    }

    return -1;
}

template <typename B, int N>
class array_vec
{
public:

    using value_type = B;
    using mask_type = array_mask<sizeof(B), N>;
    using lanes_type = std::array<B, static_cast<std::size_t>(N)>;

    static constexpr std::integral_constant<int, N> size {};

private:

    // Integer + - * << ~ & | ^ wrap through this unsigned type and convert back, which
    // is modular (C++20), so narrow lanes never overflow a promoted int
    using wrap_type = lane_arith_t<B>;
    using mask_lane_type = typename mask_type::lane_type;

    static constexpr auto lanes {static_cast<std::size_t>(N)};

    // See array_mask: Win32 /O2 uses aligned SSE moves on these lanes.
#if defined(_MSC_VER) && !defined(__clang__) && defined(_M_IX86)
    alignas(16) lanes_type lanes_ {};
#else
    lanes_type lanes_ {};
#endif

    template <typename F>
    static constexpr auto wrap_op(const array_vec& lhs, const array_vec& rhs, F f) noexcept -> array_vec
    {
        return array_vec{make_lanes<B, lanes>([&](const std::size_t i)
        {
            return f(static_cast<wrap_type>(lhs.lanes_[i]), static_cast<wrap_type>(rhs.lanes_[i]));
        })};
    }

    template <typename F>
    static constexpr auto plain_op(const array_vec& lhs, const array_vec& rhs, F f) noexcept -> array_vec
    {
        return array_vec{make_lanes<B, lanes>([&](const std::size_t i) { return f(lhs.lanes_[i], rhs.lanes_[i]); })};
    }

    // The value to compare a lane by. The workaround maps signed bytes to unsigned ones of the
    // same order, which never become the sign mask that MSVC gets wrong.
    static constexpr auto compare_key(const B x) noexcept
    {
        if constexpr (msvc_x86_workarounds && std::is_same_v<B, std::int8_t>)
        {
            return static_cast<unsigned>(static_cast<std::uint8_t>(x)) ^ 0x80U;
        }
        else
        {
            return x;
        }
    }

    template <typename F>
    static constexpr auto compare(const array_vec& lhs, const array_vec& rhs, F f) noexcept -> mask_type
    {
        return mask_type{raw_lanes, make_lanes<mask_lane_type, lanes>([&](const std::size_t i)
        {
            return mask_type::lane_of(f(compare_key(lhs.lanes_[i]), compare_key(rhs.lanes_[i])));
        })};
    }

    // MSVC ARM64 crashes (C1001) on the expanded form of a narrowing to half width into
    // 16 bytes (u32 x 8 to u16), and miscompiles the loop form of a widening
    template <typename U>
    static constexpr auto convert_lanes(const std::array<U, lanes>& from) noexcept -> lanes_type
    {
        if constexpr (msvc_arm64_workarounds && sizeof(B) < sizeof(U))
        {
            lanes_type res {};
            for (std::size_t i {}; i < lanes; ++i)
            {
                res[i] = static_cast<B>(from[i]);
            }

            return res;
        }
        else
        {
            return make_lanes<B, lanes>([&from](const std::size_t i) { return from[i]; });
        }
    }

public:

    constexpr array_vec() noexcept = default;

    explicit constexpr array_vec(const B x) noexcept
        : lanes_ {make_lanes<B, lanes>([x](std::size_t) { return x; })} {}

    explicit constexpr array_vec(const lanes_type& a) noexcept : lanes_ {a} {}

    // Lane i is gen(std::integral_constant<int, i>{})
    template <typename G>
        requires std::invocable<G&, std::integral_constant<int, 0>>
    explicit constexpr array_vec(G&& gen)
        : lanes_ {[&gen]<std::size_t... I>(std::index_sequence<I...>)
                  {
                      return lanes_type{{static_cast<B>(gen(std::integral_constant<int, static_cast<int>(I)>{}))...}};
                  }(std::make_index_sequence<lanes>{})} {}

    template <typename U>
        requires (!std::is_same_v<U, B>)
    explicit constexpr array_vec(const array_vec<U, N>& other) noexcept
        : lanes_ {convert_lanes(other.raw())} {}

    [[nodiscard]] constexpr auto raw() const noexcept -> const lanes_type& { return lanes_; }

    [[nodiscard]] constexpr auto operator[](const int i) const noexcept -> B
    {
        return lanes_[static_cast<std::size_t>(i)];
    }

    friend constexpr auto operator+(const array_vec& lhs, const array_vec& rhs) noexcept -> array_vec
    {
        return wrap_op(lhs, rhs, [](const wrap_type x, const wrap_type y) { return static_cast<wrap_type>(x + y); });
    }

    friend constexpr auto operator-(const array_vec& lhs, const array_vec& rhs) noexcept -> array_vec
    {
        return wrap_op(lhs, rhs, [](const wrap_type x, const wrap_type y) { return static_cast<wrap_type>(x - y); });
    }

    friend constexpr auto operator*(const array_vec& lhs, const array_vec& rhs) noexcept -> array_vec
    {
        return wrap_op(lhs, rhs, [](const wrap_type x, const wrap_type y) { return static_cast<wrap_type>(x * y); });
    }

    // Integer callers send a zero divisor lane to the cold path first, and float lanes
    // divide by zero by design. MSVC can not see either and warns C4723 on the lane division.
    #ifdef _MSC_VER
    #  pragma warning(push)
    #  pragma warning(disable: 4723)
    #endif

    // Precondition: no zero lane in rhs
    friend constexpr auto operator/(const array_vec& lhs, const array_vec& rhs) noexcept -> array_vec
    {
        return plain_op(lhs, rhs, [](const B x, const B y) { return x / y; });
    }

    // Precondition: no zero lane in rhs
    friend constexpr auto operator%(const array_vec& lhs, const array_vec& rhs) noexcept -> array_vec
    {
        return plain_op(lhs, rhs, [](const B x, const B y) { return x % y; });
    }

    #ifdef _MSC_VER
    #  pragma warning(pop)
    #endif

    friend constexpr auto operator&(const array_vec& lhs, const array_vec& rhs) noexcept -> array_vec
    {
        return wrap_op(lhs, rhs, [](const wrap_type x, const wrap_type y) { return static_cast<wrap_type>(x & y); });
    }

    friend constexpr auto operator|(const array_vec& lhs, const array_vec& rhs) noexcept -> array_vec
    {
        return wrap_op(lhs, rhs, [](const wrap_type x, const wrap_type y) { return static_cast<wrap_type>(x | y); });
    }

    friend constexpr auto operator^(const array_vec& lhs, const array_vec& rhs) noexcept -> array_vec
    {
        return wrap_op(lhs, rhs, [](const wrap_type x, const wrap_type y) { return static_cast<wrap_type>(x ^ y); });
    }

    // Precondition: every rhs lane is less than the lane width in bits
    friend constexpr auto operator<<(const array_vec& lhs, const array_vec& rhs) noexcept -> array_vec
    {
        return wrap_op(lhs, rhs, [](const wrap_type x, const wrap_type y) { return static_cast<wrap_type>(x << y); });
    }

    // Precondition: every rhs lane is less than the lane width in bits
    friend constexpr auto operator>>(const array_vec& lhs, const array_vec& rhs) noexcept -> array_vec
    {
        return plain_op(lhs, rhs, [](const B x, const B y) { return x >> y; });
    }

    friend constexpr auto operator~(const array_vec& v) noexcept -> array_vec
    {
        return array_vec{make_lanes<B, lanes>([&v](const std::size_t i) { return ~static_cast<wrap_type>(v.lanes_[i]); })};
    }

    // Exact comparison is the intent for floating point lanes too, as in std::simd
    #ifdef __clang__
    #  pragma clang diagnostic push
    #  pragma clang diagnostic ignored "-Wfloat-equal"
    #elif defined(__GNUC__)
    #  pragma GCC diagnostic push
    #  pragma GCC diagnostic ignored "-Wfloat-equal"
    #endif

    friend constexpr auto operator==(const array_vec& lhs, const array_vec& rhs) noexcept -> mask_type
    {
        return compare(lhs, rhs, [](const auto x, const auto y) { return x == y; });
    }

    friend constexpr auto operator!=(const array_vec& lhs, const array_vec& rhs) noexcept -> mask_type
    {
        return compare(lhs, rhs, [](const auto x, const auto y) { return x != y; });
    }

    #ifdef __clang__
    #  pragma clang diagnostic pop
    #elif defined(__GNUC__)
    #  pragma GCC diagnostic pop
    #endif

    friend constexpr auto operator<(const array_vec& lhs, const array_vec& rhs) noexcept -> mask_type
    {
        return compare(lhs, rhs, [](const auto x, const auto y) { return x < y; });
    }

    friend constexpr auto operator<=(const array_vec& lhs, const array_vec& rhs) noexcept -> mask_type
    {
        return compare(lhs, rhs, [](const auto x, const auto y) { return x <= y; });
    }

    friend constexpr auto operator>(const array_vec& lhs, const array_vec& rhs) noexcept -> mask_type
    {
        return compare(lhs, rhs, [](const auto x, const auto y) { return x > y; });
    }

    friend constexpr auto operator>=(const array_vec& lhs, const array_vec& rhs) noexcept -> mask_type
    {
        return compare(lhs, rhs, [](const auto x, const auto y) { return x >= y; });
    }
};

template <typename B, int N>
using storage_t = array_vec<B, N>;

template <typename B, int N>
using mask_t = array_mask<sizeof(B), N>;

// One 128-bit register worth of lanes, the common SIMD width
template <typename B>
inline constexpr int native_lanes {static_cast<int>(16U / sizeof(B))};

// Bitwise blend of each lane, which the optimizers turn into a vector blend. Floating
// point lanes blend their bit patterns rather than converting their values.
template <typename B, int N>
[[nodiscard]] constexpr auto select(const array_mask<sizeof(B), N>& m, const array_vec<B, N>& lhs, const array_vec<B, N>& rhs) noexcept -> array_vec<B, N>
{
    if constexpr (std::is_floating_point_v<B>)
    {
        using bits_type = typename array_mask<sizeof(B), N>::lane_type;

        return array_vec<B, N>{make_lanes<B, static_cast<std::size_t>(N)>([&](const std::size_t i)
        {
            const auto bits {m.raw()[i]};
            const auto x {std::bit_cast<bits_type>(lhs.raw()[i])};
            const auto y {std::bit_cast<bits_type>(rhs.raw()[i])};
            return std::bit_cast<B>(static_cast<bits_type>((x & bits) | (y & static_cast<bits_type>(~bits))));
        })};
    }
    else
    {
        using wrap_type = wrap_type_t<B>;

        return array_vec<B, N>{make_lanes<B, static_cast<std::size_t>(N)>([&](const std::size_t i)
        {
            const auto bits {static_cast<wrap_type>(m.raw()[i])};
            return (static_cast<wrap_type>(lhs.raw()[i]) & bits) | (static_cast<wrap_type>(rhs.raw()[i]) & static_cast<wrap_type>(~bits));
        })};
    }
}

// The std backend needs these for a libstdc++ defect; here they are the plain operations
template <typename V>
[[nodiscard]] constexpr auto select_lanes(const typename V::mask_type& m, const V& lhs, const V& rhs) noexcept -> V
{
    return select(m, lhs, rhs);
}

template <typename B, int N>
[[nodiscard]] constexpr auto min(const array_vec<B, N>& lhs, const array_vec<B, N>& rhs) noexcept -> array_vec<B, N>
{
    return select(lhs < rhs, lhs, rhs);
}

template <typename B, int N>
[[nodiscard]] constexpr auto max(const array_vec<B, N>& lhs, const array_vec<B, N>& rhs) noexcept -> array_vec<B, N>
{
    return select(lhs < rhs, rhs, lhs);
}

template <typename B, int N>
[[nodiscard]] constexpr auto reduce_min(const array_vec<B, N>& v) noexcept -> B
{
    auto res {v[0]};
    for (int i {1}; i < N; ++i)
    {
        res = v[i] < res ? v[i] : res;
    }

    return res;
}

template <typename B, int N>
[[nodiscard]] constexpr auto reduce_max(const array_vec<B, N>& v) noexcept -> B
{
    auto res {v[0]};
    for (int i {1}; i < N; ++i)
    {
        res = res < v[i] ? v[i] : res;
    }

    return res;
}

template <typename V>
[[nodiscard]] constexpr auto reduce_min_lanes(const V& v) noexcept -> typename V::value_type
{
    return reduce_min(v);
}

template <typename V>
[[nodiscard]] constexpr auto reduce_max_lanes(const V& v) noexcept -> typename V::value_type
{
    return reduce_max(v);
}

// Precondition: no zero lane in b, and no lane dividing min by -1
template <typename B, int N>
constexpr auto divide_lanes(const array_vec<B, N>& a, const array_vec<B, N>& b) noexcept -> array_vec<B, N>
{
    return a / b;
}

template <typename B, int N>
constexpr auto modulo_lanes(const array_vec<B, N>& a, const array_vec<B, N>& b) noexcept -> array_vec<B, N>
{
    return a % b;
}

template <typename B, int N>
[[nodiscard]] constexpr auto to_array(const array_vec<B, N>& v) noexcept -> std::array<B, static_cast<std::size_t>(N)>
{
    return v.raw();
}

template <typename B, int N>
[[nodiscard]] constexpr auto from_array(const std::array<B, static_cast<std::size_t>(N)>& a) noexcept -> array_vec<B, N>
{
    return array_vec<B, N>{a};
}

} // namespace boost::safe_numbers::detail::simd_impl

#endif // BOOST_SAFE_NUMBERS_HAS_STD_SIMD

#endif // BOOST_SAFE_NUMBERS_DETAIL_SIMD_ARRAY_BACKEND_HPP
