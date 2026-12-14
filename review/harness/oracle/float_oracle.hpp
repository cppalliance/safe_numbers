// Independent IEEE 754 classifier for f32/f64 + - * / (PLAN 2.3, 2.7; CONTRACT C.FLOAT.CLASSIFY.1).
//
// Written from doc/modules/ROOT/pages/verification.adoc section "Floating Point" and the IEEE 754
// clauses it cites (6.1, 6.2, 7.2, 7.3), not from the library. Includes no safe_numbers header.
// Every predicate reads the bit pattern: a signaling NaN is a NaN whose quiet bit (the top
// fraction bit, IEEE 754-2008 6.2.1) is clear, and "zero" is a true zero (exponent and fraction
// all zero, either sign), so a subnormal is never zero whatever DAZ does.
//
//   auto e {sn::fp::evaluate<double>(sn::fp::fop::div, bits_of(1.0), bits_of(0.0))};
//   e.cat == sn::fp::category::divide_by_zero; e.r is the native IEEE result (+inf)
//
// The native operation runs in a noinline function on volatile bit patterns, so it is neither
// constant-folded nor contracted. Fast-math builds are out of contract (C.FLOAT.FASTMATH.1) and
// rejected here.

#ifndef SN_HARNESS_FLOAT_ORACLE_HPP
#define SN_HARNESS_FLOAT_ORACLE_HPP

#if defined(__FAST_MATH__) || (defined(__FINITE_MATH_ONLY__) && __FINITE_MATH_ONLY__)
#error "float_oracle.hpp: fast-math and finite-math builds are out of contract (C.FLOAT.FASTMATH.1)"
#endif

#include <bit>
#include <cstdint>
#include <string>
#include <type_traits>

namespace sn::fp
{

// unclassified: a non-finite result that no step of C.FLOAT.CLASSIFY.1 names (only reachable
// outside the default environment, for example 0 / subnormal under DAZ; C.FLOAT.ZERO.1).
enum class category
{
    no_error,
    overflow,
    underflow,
    divide_by_zero,
    nan_op,
    invalid_op,
    unclassified
};

enum class fop
{
    add,
    sub,
    mul,
    div
};

template <class F>
using bits_t = std::conditional_t<sizeof(F) == 4, std::uint32_t, std::uint64_t>;

template <class F>
struct layout
{
    static_assert(std::is_same_v<F, float> || std::is_same_v<F, double>);
    static constexpr int frac_bits {sizeof(F) == 4 ? 23 : 52};
    static constexpr bits_t<F> sign {bits_t<F> {1} << (sizeof(F) * 8 - 1)};
    static constexpr bits_t<F> frac {(bits_t<F> {1} << frac_bits) - 1};
    static constexpr bits_t<F> exp {~(sign | frac)};
    static constexpr bits_t<F> quiet {bits_t<F> {1} << (frac_bits - 1)};
};

template <class F>
constexpr bits_t<F> bits_of(const F x)
{
    return std::bit_cast<bits_t<F>>(x);
}

template <class F>
constexpr F from_bits(const bits_t<F> b)
{
    return std::bit_cast<F>(b);
}

template <class F>
constexpr bool is_nan(const bits_t<F> b)
{
    return (b & layout<F>::exp) == layout<F>::exp && (b & layout<F>::frac) != 0;
}
template <class F>
constexpr bool is_snan(const bits_t<F> b)
{
    return is_nan<F>(b) && (b & layout<F>::quiet) == 0;
}
template <class F>
constexpr bool is_qnan(const bits_t<F> b)
{
    return is_nan<F>(b) && (b & layout<F>::quiet) != 0;
}
template <class F>
constexpr bool is_inf(const bits_t<F> b)
{
    return (b & ~layout<F>::sign) == layout<F>::exp;
}
template <class F>
constexpr bool is_finite(const bits_t<F> b)
{
    return (b & layout<F>::exp) != layout<F>::exp;
}
template <class F>
constexpr bool is_zero(const bits_t<F> b)
{
    return (b & ~layout<F>::sign) == 0;
}
template <class F>
constexpr bool is_neg(const bits_t<F> b)
{
    return (b & layout<F>::sign) != 0;
}

// The native IEEE operation, kept out of line so it is not folded with constant operands.
// A single operation cannot be contracted; the pragma only documents the intent.
template <class F>
[[gnu::noinline]] F native(const fop o, const bits_t<F> abits, const bits_t<F> bbits)
{
#ifdef __clang__
#pragma STDC FP_CONTRACT OFF
#endif
    volatile bits_t<F> va {abits};
    volatile bits_t<F> vb {bbits};
    const F a {from_bits<F>(va)};
    const F b {from_bits<F>(vb)};
    switch (o)
    {
        case fop::add:
            return a + b;
        case fop::sub:
            return a - b;
        case fop::mul:
            return a * b;
        case fop::div:
            return a / b;
    }
    return a;
}

// C.FLOAT.CLASSIFY.1 in its priority order, from operand and result bit patterns.
template <class F>
constexpr category classify(const fop o, const bits_t<F> a, const bits_t<F> b, const bits_t<F> r)
{
    // 1. A finite result is no error (gradual underflow included, C.FLOAT.CLASSIFY.2).
    if (is_finite<F>(r))
    {
        return category::no_error;
    }
    // 2. A signaling operand: invalid (7.2.a), ahead of every other case.
    if (is_snan<F>(a) || is_snan<F>(b))
    {
        return category::invalid_op;
    }
    // 3. The operation's own indeterminate form (7.2.b, 7.2.c, 7.2.d).
    const auto both_inf {is_inf<F>(a) && is_inf<F>(b)};
    switch (o)
    {
        case fop::add:
            if (both_inf && is_neg<F>(a) != is_neg<F>(b))
            {
                return category::invalid_op;
            }
            break;
        case fop::sub:
            if (both_inf && is_neg<F>(a) == is_neg<F>(b))
            {
                return category::invalid_op;
            }
            break;
        case fop::mul:
            if ((is_zero<F>(a) && is_inf<F>(b)) || (is_inf<F>(a) && is_zero<F>(b)))
            {
                return category::invalid_op;
            }
            break;
        case fop::div:
            if ((is_zero<F>(a) && is_zero<F>(b)) || both_inf)
            {
                return category::invalid_op;
            }
            // 4. Finite nonzero dividend over a true zero (7.3).
            if (is_finite<F>(a) && !is_zero<F>(a) && is_zero<F>(b))
            {
                return category::divide_by_zero;
            }
            break;
    }
    // 5. A quiet NaN operand (6.2).
    if (is_nan<F>(a) || is_nan<F>(b))
    {
        return category::nan_op;
    }
    // 6. A non-NaN infinity: positive is overflow, negative is underflow (6.1).
    if (is_inf<F>(r))
    {
        return is_neg<F>(r) ? category::underflow : category::overflow;
    }
    return category::unclassified;
}

template <class F>
struct evaluation
{
    F r;
    category cat;
};

template <class F>
evaluation<F> evaluate(const fop o, const bits_t<F> a, const bits_t<F> b)
{
    const F r {native<F>(o, a, b)};
    return evaluation<F> {r, classify<F>(o, a, b, bits_of(r))};
}

inline const char* to_string(const category c)
{
    constexpr const char* names[] {"no_error", "overflow",   "underflow",   "divide_by_zero",
                                   "nan_op",   "invalid_op", "unclassified"};
    return names[static_cast<int>(c)];
}

inline const char* to_string(const fop o)
{
    constexpr const char* names[] {"addition", "subtraction", "multiplication", "division"};
    return names[static_cast<int>(o)];
}

// Exception type of the throwing float types (C.FLOAT.THROW.1); "" for no_error.
inline const char* expected_exception(const category c)
{
    switch (c)
    {
        case category::no_error:
            return "";
        case category::overflow:
            return "std::overflow_error";
        case category::underflow:
            return "std::underflow_error";
        default:
            return "std::domain_error";
    }
}

// Handler error_kind name for a category (C.FLOAT.HANDLER.1); "" for no_error.
inline const char* expected_handler_kind(const category c)
{
    switch (c)
    {
        case category::overflow:
            return "overflow";
        case category::underflow:
            return "underflow";
        case category::divide_by_zero:
            return "divide_by_zero";
        case category::nan_op:
            return "nan_operation";
        case category::invalid_op:
            return "invalid_operation";
        default:
            return "";
    }
}

// Message of the throwing policy (C.FLOAT.THROW.1; mostly DERIVED, compare on its own channel).
template <class F>
std::string expected_message(const fop o, const category c)
{
    const std::string tail {std::string {" detected in "} + (sizeof(F) == 4 ? "f32 " : "f64 ") + to_string(o)};
    switch (c)
    {
        case category::overflow:
            return "Overflow" + tail;
        case category::underflow:
            return "Underflow" + tail;
        case category::nan_op:
            return "Operation with NAN" + tail;
        case category::invalid_op:
            return "Invalid operation (IEEE 754-2008 section 7.2)" + tail;
        case category::divide_by_zero:
            return "Division by zero" + tail;
        default:
            return "";
    }
}

// Value comparison for C.FLOAT.VALUE.1: bit-identical, except that any two NaNs match
// (payload propagation is not part of the contract).
template <class F>
constexpr bool same_value(const bits_t<F> x, const bits_t<F> y)
{
    return x == y || (is_nan<F>(x) && is_nan<F>(y));
}

} // namespace sn::fp

#endif // SN_HARNESS_FLOAT_ORACLE_HPP
