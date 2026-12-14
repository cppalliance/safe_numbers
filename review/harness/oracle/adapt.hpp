// Glue between safe_numbers types and the int oracle (observation side).
//
//   int_type_of<T>()   descriptor {bits, signed} of a safe integer type
//   policy_of<T>()     the oracle policy of a safe integer type (handler for basic_*<H>)
//   to_z<Z>(v)         exact value of a safe type, a builtin integer or a Boost.Int128 value
//   from_z<T>(z)       builds the safe type T holding z (z must be in range)
//
// 128-bit values are read and built through the .high/.low words only, never through
// Boost.Int128 arithmetic (PLAN 2.7).

#ifndef SN_HARNESS_ADAPT_HPP
#define SN_HARNESS_ADAPT_HPP

#include "oracle/int_oracle.hpp"
#include <boost/safe_numbers/overflow_policy.hpp>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace sn::oracle
{

template <class T>
constexpr int_type int_type_of()
{
    using B = typename T::basis_type;
    return int_type {static_cast<int>(sizeof(B) * 8), std::numeric_limits<B>::is_signed};
}

template <class T>
constexpr policy policy_of()
{
    using P = std::remove_cv_t<decltype(T::error_policy)>;
    if constexpr (std::is_same_v<P, boost::safe_numbers::overflow_policy>)
    {
        switch (T::error_policy)
        {
            case boost::safe_numbers::overflow_policy::saturate:
                return policy::saturate;
            case boost::safe_numbers::overflow_policy::strict:
                return policy::strict;
            default:
                return policy::throw_exception;
        }
    }
    else
    {
        return policy::handler;
    }
}

template <class Z = big, class V>
Z to_z(const V& v)
{
    if constexpr (std::is_same_v<V, bool>)
    {
        return Z {v ? 1 : 0};
    }
    else if constexpr (std::is_integral_v<V>)
    {
        return Z {v};
    }
    else if constexpr (requires {
                           v.high;
                           v.low;
                       })
    {
        static_assert(std::is_same_v<Z, big>, "128-bit values need Z = cpp_int");
        big r {big {static_cast<std::uint64_t>(v.high)} << 64};
        r += big {static_cast<std::uint64_t>(v.low)};
        if (std::numeric_limits<V>::is_signed && (static_cast<std::uint64_t>(v.high) >> 63) != 0)
        {
            r -= big {1} << 128;
        }
        return r;
    }
    else
    {
        using B = typename V::basis_type;
        return to_z<Z>(static_cast<B>(v));
    }
}

template <class T, class Z>
T from_z(const Z& z)
{
    using B = typename T::basis_type;
    if constexpr (std::is_integral_v<B>)
    {
        return T {static_cast<B>(z)};
    }
    else
    {
        const big u {z < 0 ? big {big {z} + (big {1} << 128)} : big {z}};
        const auto lo {static_cast<std::uint64_t>(u & big {UINT64_MAX})};
        const auto hi {static_cast<std::uint64_t>(u >> 64)};
        if constexpr (std::numeric_limits<B>::is_signed)
        {
            return T {B {static_cast<std::int64_t>(hi), lo}};
        }
        else
        {
            return T {B {hi, lo}};
        }
    }
}

} // namespace sn::oracle

#endif // SN_HARNESS_ADAPT_HPP
