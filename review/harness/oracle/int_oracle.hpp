// Integer oracle for the safe_numbers review (PLAN 2.1, 2.2, 2.7).
//
// Pure expectation side: it includes no safe_numbers header and never calls the library.
// Input: a type descriptor (bits, signedness), a policy, an op and exact operands.
// Output: what CONTRACT.md says must happen (value, value + flag, engaged optional,
// nullopt, exception type, exit, handler call, or ill-formed).
//
// Z is the exact integer type: boost::multiprecision::cpp_int by default. Z = std::int64_t
// is allowed for bits <= 16 only (every intermediate fits); the exhaustive sweeps use it for
// speed, and the selftest cross-checks it against cpp_int over the full 8-bit space.

#ifndef SN_HARNESS_INT_ORACLE_HPP
#define SN_HARNESS_INT_ORACLE_HPP

#include <boost/multiprecision/cpp_int.hpp>
#include <cstdint>
#include <stdexcept>
#include <string>

namespace sn::oracle
{

using big = boost::multiprecision::cpp_int;

struct int_type
{
    int bits;
    bool is_signed;
};

enum class op
{
    add,
    sub,
    mul,
    div,
    mod,
    shl,
    shr,
    neg,
    inc,
    dec,
    abs_diff,
    div_ceil,
    next_multiple_of,
    isqrt,
    gcd,
    lcm,
    midpoint,
    ipow
};

enum class policy
{
    throw_exception,
    saturate,
    overflow_tuple,
    checked,
    strict,
    widen,
    handler
};

// Mirrors boost::safe_numbers::error_kind for integers; none means no error.
enum class kind
{
    none,
    overflow,
    underflow,
    divide_by_zero
};

// any: an exception must reach the caller but the contract does not fix its type.
enum class exc
{
    none,
    overflow_error,
    underflow_error,
    domain_error,
    any
};

enum class outcome
{
    value,
    value_flag,
    engaged,
    nullopt,
    throws,
    exits,
    handler,
    ill_formed,
    unsupported
};

// Error classes of the exact step, before any policy is applied.
enum class err
{
    none,
    over,
    under,
    div_zero,
    min_neg1,
    shift
};

template <class Z>
struct expectation
{
    outcome form {outcome::value};
    Z value {};                // value, value_flag, engaged: the result; handler: the fallback argument
    bool flag {false};         // value_flag only
    exc exception {exc::none}; // throws only
    kind error {kind::none};   // the failure kind for throws, exits and handler
    err cls {err::none};       // the exact-step class (selects the message)
    const char* clause {""};
    bool derived {false}; // true when the expectation rests on a DERIVED part of the clause
};

template <class Z>
inline Z pow2(const int n)
{
    return Z {1} << n;
}

template <class Z>
inline Z min_of(const int_type t)
{
    return t.is_signed ? Z {-pow2<Z>(t.bits - 1)} : Z {0};
}

template <class Z>
inline Z max_of(const int_type t)
{
    return t.is_signed ? Z {pow2<Z>(t.bits - 1) - 1} : Z {pow2<Z>(t.bits) - 1};
}

// The value congruent to r modulo 2^bits that lies in the range of t.
template <class Z>
inline Z wrap(const int_type t, const Z& r)
{
    const Z m {pow2<Z>(t.bits)};
    Z v {r % m};
    if (v < 0)
    {
        v += m;
    }
    if (t.is_signed && v > max_of<Z>(t))
    {
        v -= m;
    }
    return v;
}

template <class Z>
inline int bit_width(Z v)
{
    auto n {0};
    while (v > 0)
    {
        v >>= 1;
        ++n;
    }
    return n;
}

template <class Z>
inline Z abs_of(const Z& v)
{
    return v < 0 ? Z {-v} : v;
}

template <class Z>
inline Z gcd_of(Z a, Z b)
{
    a = abs_of(a);
    b = abs_of(b);
    while (b != 0)
    {
        Z t {a % b};
        a = b;
        b = t;
    }
    return a;
}

// Floor of the square root of v >= 0 by bisection (no library call).
template <class Z>
inline Z isqrt_of(const Z& v)
{
    Z lo {0};
    Z hi {v + 1};
    while (hi - lo > 1)
    {
        Z mid {(lo + hi) / 2};
        if (mid * mid <= v)
        {
            lo = mid;
        }
        else
        {
            hi = mid;
        }
    }
    return lo;
}

// Exact step: the mathematical result and the error class, independent of the policy.
// wrapped: what overflow_tuple returns on error; fallback: what a handler receives.
template <class Z>
struct exact_result
{
    err e {err::none};
    Z r {};
    Z wrapped {};
    Z fallback {};
};

template <class Z>
inline exact_result<Z> exact(const op o, const int_type t, const Z& a, const Z& b = Z {})
{
    if constexpr (std::is_integral_v<Z>)
    {
        if (t.bits > 16)
        {
            throw std::logic_error {"sn::oracle: builtin Z only for bits <= 16"};
        }
    }
    const Z lo {min_of<Z>(t)};
    const Z hi {max_of<Z>(t)};
    const auto n {t.bits};
    exact_result<Z> x {};
    const auto range_check = [&](const Z& r)
    {
        x.r = r;
        x.wrapped = wrap(t, r);
        x.fallback = x.wrapped;
        x.e = r > hi ? err::over : (r < lo ? err::under : err::none);
    };
    switch (o)
    {
        case op::add:
            range_check(a + b);
            break;
        case op::sub:
            range_check(a - b);
            break;
        case op::mul:
            range_check(a * b);
            break;
        case op::div:
        case op::mod:
            if (b == 0)
            {
                x.e = err::div_zero;
                x.fallback = a;
            }
            else if (t.is_signed && a == lo && b == -1)
            {
                x.e = err::min_neg1;
                x.r = o == op::div ? Z {-a} : Z {0};
                x.wrapped = o == op::div ? lo : Z {0};
                x.fallback = x.wrapped;
            }
            else
            {
                x.r = o == op::div ? Z {a / b} : Z {a % b};
            }
            break;
        case op::shl:
        {
            if (b < 0)
            {
                x.e = err::shift; // only signed types have negative amounts, and their shifts are ill-formed
                break;
            }
            const auto big_shift {b >= n};
            const int s {big_shift ? 0 : static_cast<int>(b)};
            x.r = big_shift ? Z {0} : Z {a << s};
            x.wrapped = big_shift ? Z {0} : wrap(t, x.r);
            x.fallback = wrap(t, Z {a << static_cast<int>(b % n)});
            x.e = (big_shift || bit_width(a) + s >= n) ? err::shift : err::none;
            break;
        }
        case op::shr:
        {
            if (b < 0)
            {
                x.e = err::shift;
                break;
            }
            const auto big_shift {b >= n};
            x.r = big_shift ? Z {0} : Z {a >> static_cast<int>(b)};
            x.wrapped = Z {0};
            x.fallback = Z {a >> static_cast<int>(b % n)};
            x.e = big_shift ? err::shift : err::none;
            break;
        }
        case op::neg:
            x.r = -a;
            x.e = a == lo && t.is_signed ? err::over : err::none;
            x.wrapped = wrap(t, x.r);
            x.fallback = x.wrapped;
            break;
        case op::inc:
            range_check(a + 1);
            break;
        case op::dec:
            range_check(a - 1);
            break;
        case op::abs_diff:
            range_check(abs_of(Z {a - b}));
            break;
        case op::div_ceil:
        case op::next_multiple_of:
            if (b == 0)
            {
                x.e = err::div_zero;
            }
            else
            {
                Z q {a / b};
                if (q * b != a && ((a < 0) == (b < 0)))
                {
                    ++q; // truncation went down; the ceiling is one more
                }
                range_check(o == op::div_ceil ? q : Z {q * b});
            }
            break;
        case op::isqrt:
            x.r = isqrt_of(a);
            break;
        case op::gcd:
            range_check(gcd_of(a, b));
            break;
        case op::lcm:
            range_check((a == 0 || b == 0) ? Z {0} : Z {abs_of(Z {a / gcd_of(a, b) * b})});
            break;
        case op::midpoint:
            x.r = a + (b - a) / 2;
            break;
        case op::ipow:
            if (a <= 1 || b == 0)
            {
                range_check(b == 0 ? Z {1} : a);
            }
            else if (b >= n)
            {
                x.e = err::over; // a >= 2 so a^b >= 2^b > MAX
            }
            else
            {
                Z p {1};
                for (Z i {0}; i < b; ++i)
                {
                    p *= a;
                }
                range_check(p);
            }
            break;
    }
    return x;
}

inline kind kind_of(const err e)
{
    switch (e)
    {
        case err::none:
            return kind::none;
        case err::under:
            return kind::underflow;
        case err::div_zero:
            return kind::divide_by_zero;
        default:
            return kind::overflow;
    }
}

// Exception type of the throw_exception policy (C.UINT.TABLE.1, C.SINT.TABLE.1).
inline exc exception_of(const op o, const err e)
{
    if (e == err::div_zero)
    {
        return exc::domain_error;
    }
    if (o == op::neg)
    {
        return exc::domain_error;
    }
    return e == err::under ? exc::underflow_error : exc::overflow_error;
}

inline const char* clause_of(const op o, const int_type t, const policy p)
{
    if (p == policy::widen)
    {
        return "C.POLICY.WIDEN.1";
    }
    switch (o)
    {
        case op::shl:
            return "C.UINT.SHL.1";
        case op::shr:
            return "C.UINT.SHR.1";
        case op::neg:
            return "C.SINT.NEG.1";
        case op::abs_diff:
            return "C.UTIL.ABSDIFF.1";
        case op::div_ceil:
        case op::next_multiple_of:
            return "C.UTIL.DIVCEIL.1";
        case op::isqrt:
            return "C.UTIL.ISQRT.1";
        case op::gcd:
            return "C.NUM.GCD.1";
        case op::lcm:
            return "C.NUM.LCM.1";
        case op::midpoint:
            return "C.NUM.MID.1";
        case op::ipow:
            return "C.UTIL.IPOW.1";
        default:
            break;
    }
    if (p == policy::handler)
    {
        return "C.HANDLER.FALLBACK.1";
    }
    return t.is_signed ? "C.SINT.TABLE.1" : "C.UINT.TABLE.1";
}

inline bool is_utility(const op o)
{
    return o >= op::abs_diff;
}

// The clamp value of the saturate policy (C.UINT.TABLE.1, C.SINT.TABLE.1, C.SINT.SAT.1).
template <class Z>
inline Z saturated(const op o, const int_type t, const err e)
{
    if (o == op::shr || (o == op::mod && e == err::min_neg1))
    {
        return Z {0};
    }
    if (e == err::under)
    {
        return min_of<Z>(t);
    }
    return max_of<Z>(t); // over, shl, MIN / -1, -MIN, ++ at MAX
}

// The expected outcome under policy p, given the exact step r = exact(o, t, a, b).
// Sweeps call exact() once per input and respond() once per policy.
template <class Z>
inline expectation<Z> respond(const int_type t, const policy p, const op o, const Z& a, const Z& b,
                              const exact_result<Z>& r)
{
    expectation<Z> x {};
    x.clause = clause_of(o, t, p);

    // Operations the API does not have for this type or policy.
    const auto unary {o == op::neg || o == op::inc || o == op::dec};
    if ((o == op::neg && !t.is_signed) || ((o == op::shl || o == op::shr) && t.is_signed) ||
        (unary && (p == policy::overflow_tuple || p == policy::checked || p == policy::widen)) ||
        (o == op::isqrt && t.is_signed) || (o == op::ipow && t.is_signed))
    {
        x.form = outcome::ill_formed;
        return x;
    }
    if (is_utility(o) && p != policy::throw_exception)
    {
        x.form = outcome::unsupported; // utilities are covered for the default types only
        return x;
    }
    if (p == policy::widen)
    {
        if ((o == op::add || o == op::mul) && t.bits < 128)
        {
            x.value = o == op::add ? Z {a + b} : Z {a * b};
            return x;
        }
        x.form = (o == op::shl) ? outcome::unsupported : outcome::ill_formed; // shl<widen>: C.POLICY.WIDEN.2
        return x;
    }
    if (o == op::next_multiple_of && b < 0)
    {
        x.form = outcome::unsupported; // not settled (C.UTIL.DIVCEIL.1)
        return x;
    }

    x.cls = r.e;
    if (r.e == err::none)
    {
        x.value = r.r;
        if (p == policy::overflow_tuple)
        {
            x.form = outcome::value_flag;
        }
        else if (p == policy::checked)
        {
            x.form = outcome::engaged;
        }
        return x;
    }

    x.error = kind_of(r.e);
    if (is_utility(o))
    {
        x.form = outcome::throws;
        x.derived = true;
        x.exception = (o == op::gcd || o == op::lcm) ? exc::any
                      : r.e == err::div_zero         ? exc::domain_error
                                                     : exc::overflow_error;
        return x;
    }
    const auto div_like {o == op::div || o == op::mod};
    // DERIVED parts: kinds for mod by zero, MIN / -1, MIN % -1, ++ and --; checked_mod(MIN, -1);
    // the 0 of overflowing_shl for rhs >= N (C.HANDLER.KIND.1, C.SINT.TABLE.1, C.UINT.SHL.2).
    x.derived = (p == policy::handler &&
                 ((o == op::mod && r.e == err::div_zero) || r.e == err::min_neg1 || o == op::inc || o == op::dec)) ||
                (p == policy::checked && o == op::mod && r.e == err::min_neg1) ||
                (p == policy::overflow_tuple && o == op::shl && b >= t.bits);
    switch (p)
    {
        case policy::throw_exception:
            x.form = outcome::throws;
            x.exception = exception_of(o, r.e);
            break;
        case policy::saturate:
            if (r.e == err::div_zero)
            {
                x.form = outcome::throws;
                x.exception = exc::domain_error;
            }
            else
            {
                x.value = saturated<Z>(o, t, r.e);
            }
            break;
        case policy::overflow_tuple:
            if (r.e == err::div_zero && div_like)
            {
                x.form = outcome::throws;
                x.exception = exc::domain_error;
            }
            else
            {
                x.form = outcome::value_flag;
                x.value = r.wrapped;
                x.flag = true;
            }
            break;
        case policy::checked:
            x.form = outcome::nullopt;
            break;
        case policy::strict:
            x.form = outcome::exits;
            break;
        case policy::handler:
            x.form = outcome::handler;
            x.value = r.fallback;
            break;
        case policy::widen:
            break;
    }
    return x;
}

// The expected outcome of op under policy p for operands a, b of type t.
template <class Z = big>
inline expectation<Z> expect(const int_type t, const policy p, const op o, const Z& a, const Z& b = Z {})
{
    return respond(t, p, o, a, b, exact(o, t, a, b));
}

// "u8", "i128", ...
inline std::string type_name(const int_type t)
{
    return (t.is_signed ? "i" : "u") + std::to_string(t.bits);
}

// The message of the throwing policy (and the handler's msg argument). Most are DERIVED
// (C.UINT.TABLE.1, C.SINT.TABLE.1): compare them on a separate channel from the value.
// Returns "" where no message is stated.
inline std::string expected_message(const int_type t, const op o, const err e)
{
    const auto tn {type_name(t)};
    const auto up {e == err::under};
    const char* verb {o == op::add ? "addition" : o == op::sub ? "subtraction" : "multiplication"};
    switch (o)
    {
        case op::add:
        case op::sub:
        case op::mul:
            return std::string {up ? "Underflow" : "Overflow"} + " detected in " + tn + " " + verb;
        case op::div:
        case op::mod:
        {
            const char* w {o == op::div ? "division" : "modulo"};
            if (e == err::div_zero)
            {
                return t.is_signed ? "Division by zero in " + tn + " " + w : "Unsigned " + tn + " " + w + " by zero";
            }
            return "Overflow detected in " + tn + " " + w;
        }
        case op::shl:
            return "Left shift past the end of " + tn + " type width";
        case op::shr:
            return "Right shift past the end of " + tn + " type width";
        case op::neg:
            return "Overflow in " + tn + " unary minus operator";
        case op::inc:
            return "Overflow detected in " + tn + " increment";
        case op::dec:
            return "Underflow detected in " + tn + " decrement";
        default:
            return "";
    }
}

inline const char* to_string(const exc e)
{
    switch (e)
    {
        case exc::none:
            return "none";
        case exc::overflow_error:
            return "std::overflow_error";
        case exc::underflow_error:
            return "std::underflow_error";
        case exc::domain_error:
            return "std::domain_error";
        case exc::any:
            return "any exception";
    }
    return "?";
}

inline const char* to_string(const kind k)
{
    switch (k)
    {
        case kind::none:
            return "none";
        case kind::overflow:
            return "overflow";
        case kind::underflow:
            return "underflow";
        case kind::divide_by_zero:
            return "divide_by_zero";
    }
    return "?";
}

inline const char* to_string(const op o)
{
    constexpr const char* names[] {"add",
                                   "sub",
                                   "mul",
                                   "div",
                                   "mod",
                                   "shl",
                                   "shr",
                                   "neg",
                                   "inc",
                                   "dec",
                                   "abs_diff",
                                   "div_ceil",
                                   "next_multiple_of",
                                   "isqrt",
                                   "gcd",
                                   "lcm",
                                   "midpoint",
                                   "ipow"};
    return names[static_cast<int>(o)];
}

inline const char* to_string(const policy p)
{
    constexpr const char* names[] {"throw_exception", "saturate", "overflow_tuple", "checked",
                                   "strict",          "widen",    "handler"};
    return names[static_cast<int>(p)];
}

inline const char* to_string(const outcome f)
{
    constexpr const char* names[] {"value", "value+flag", "engaged",    "nullopt",    "throws",
                                   "exits", "handler",    "ill-formed", "unsupported"};
    return names[static_cast<int>(f)];
}

template <class Z>
inline std::string describe(const expectation<Z>& x)
{
    std::string s {to_string(x.form)};
    switch (x.form)
    {
        case outcome::value:
        case outcome::engaged:
            s += " " + big {x.value}.str();
            break;
        case outcome::value_flag:
            s += " (" + big {x.value}.str() + ", " + (x.flag ? "true" : "false") + ")";
            break;
        case outcome::throws:
            s += std::string {" "} + to_string(x.exception);
            break;
        case outcome::handler:
            s += std::string {" ("} + to_string(x.error) + ", " + big {x.value}.str() + ")";
            break;
        default:
            break;
    }
    return s + " [" + x.clause + (x.derived ? ", DERIVED" : "") + "]";
}

} // namespace sn::oracle

#endif // SN_HARNESS_INT_ORACLE_HPP
