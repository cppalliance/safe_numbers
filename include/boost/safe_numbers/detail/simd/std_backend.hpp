// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

#ifndef BOOST_SAFE_NUMBERS_DETAIL_SIMD_STD_BACKEND_HPP
#define BOOST_SAFE_NUMBERS_DETAIL_SIMD_STD_BACKEND_HPP

#include <boost/safe_numbers/detail/simd/config.hpp>

#ifdef BOOST_SAFE_NUMBERS_HAS_STD_SIMD

namespace boost::safe_numbers::detail::simd_impl {

// Lane storage is the C++26 vector of the basis type, so every lane operation
// below is the standard one; the wrapper only adds the error checks.
template <typename B, int N>
using storage_t = std::simd::vec<B, N>;

template <typename B, int N>
using mask_t = std::simd::mask<B, N>;

// One register of B lanes on the target
template <typename B>
inline constexpr int native_lanes {std::simd::vec<B>::size()};

using std::simd::all_of;
using std::simd::any_of;
using std::simd::none_of;
using std::simd::reduce_count;
using std::simd::reduce_min_index;
using std::simd::reduce_max_index;
using std::simd::select;
using std::simd::min;
using std::simd::max;
using std::simd::reduce_min;
using std::simd::reduce_max;

// libstdc++ 16 with AVX-512 pads a vector whose lane count is not a power of two with zero
// lanes, and / and % may divide those too: a SIGFPE at run time, and not a constant
// expression. Only that configuration divides lane by lane, because elsewhere GCC divides
// some lane types much faster through floating point.
template <int N>
inline constexpr bool divide_by_lane {
#ifdef __AVX512F__
    (N & (N - 1)) != 0
#else
    false
#endif
};

// Precondition: no zero lane in b, and no lane dividing min by -1
template <typename B, int N>
constexpr auto divide_lanes(const storage_t<B, N>& a, const storage_t<B, N>& b) noexcept -> storage_t<B, N>
{
    if constexpr (divide_by_lane<N>)
    {
        return storage_t<B, N>{[&a, &b](const auto i) { return static_cast<B>(a[i] / b[i]); }};
    }
    else
    {
        return a / b;
    }
}

template <typename B, int N>
constexpr auto modulo_lanes(const storage_t<B, N>& a, const storage_t<B, N>& b) noexcept -> storage_t<B, N>
{
    if constexpr (divide_by_lane<N>)
    {
        return storage_t<B, N>{[&a, &b](const auto i) { return static_cast<B>(a[i] % b[i]); }};
    }
    else
    {
        return a % b;
    }
}

template <typename B, int N>
constexpr auto to_array(const storage_t<B, N>& v) noexcept -> std::array<B, static_cast<std::size_t>(N)>
{
    std::array<B, static_cast<std::size_t>(N)> res {};
    for (std::size_t i {}; i < static_cast<std::size_t>(N); ++i)
    {
        res[i] = v[static_cast<int>(i)];
    }

    return res;
}

template <typename B, int N>
constexpr auto from_array(const std::array<B, static_cast<std::size_t>(N)>& a) noexcept -> storage_t<B, N>
{
    return storage_t<B, N>{[&a](const auto i) { return a[static_cast<std::size_t>(i)]; }};
}

} // namespace boost::safe_numbers::detail::simd_impl

#endif // BOOST_SAFE_NUMBERS_HAS_STD_SIMD

#endif // BOOST_SAFE_NUMBERS_DETAIL_SIMD_STD_BACKEND_HPP
