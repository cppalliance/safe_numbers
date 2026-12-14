// H1: exception type and what() of an erroring operation, constant evaluation (C++26
// constexpr exceptions, GCC 16) against runtime. Prints one line per case that differs.
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <array>
#include <cstdio>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <type_traits>

using namespace boost::safe_numbers;
namespace bsn = boost::safe_numbers;

struct msg_t
{
    std::array<char, 160> s {};
    int kind {0}; // -1 not constant, 0 no exception, 1 overflow, 2 underflow, 3 domain, 4 other std, 5 invalid_argument
};

template <typename F, typename... Args>
constexpr auto capture(F f, Args... args) -> msg_t
{
    msg_t m {};
    auto fill = [&m](const char* w)
    {
        std::size_t i {0};
        for (; w[i] != '\0' && i + 1 < m.s.size(); ++i)
        {
            m.s[i] = w[i];
        }
    };
    try
    {
        static_cast<void>(f(args...));
    }
    catch (const std::overflow_error& e)
    {
        m.kind = 1;
        fill(e.what());
    }
    catch (const std::underflow_error& e)
    {
        m.kind = 2;
        fill(e.what());
    }
    catch (const std::domain_error& e)
    {
        m.kind = 3;
        fill(e.what());
    }
    catch (const std::invalid_argument& e)
    {
        m.kind = 5;
        fill(e.what());
    }
    catch (const std::exception& e)
    {
        m.kind = 4;
        fill(e.what());
    }
    return m;
}

template <auto F>
concept ce_ok = requires { typename std::integral_constant<int, ((void)F(), 0)>; };

template <auto F>
constexpr auto sn_ce() -> msg_t
{
    if constexpr (ce_ok<F>)
    {
        constexpr msg_t m {F()};
        return m;
    }
    else
    {
        msg_t m {};
        m.kind = -1;
        return m;
    }
}

static int n_cases {0};
static int n_diff_type {0};
static int n_diff_msg {0};
static int n_not_const {0};
static int n_const_noerr {0};

static const char* kname(int k)
{
    switch (k)
    {
        case -1: return "not-constant";
        case 0: return "no-exception";
        case 1: return "overflow_error";
        case 2: return "underflow_error";
        case 3: return "domain_error";
        case 5: return "invalid_argument";
        default: return "other";
    }
}

static void report(const char* tname, const char* label, const msg_t& ce, const msg_t& rt)
{
    ++n_cases;
    if (ce.kind == -1)
    {
        ++n_not_const;
        #ifdef SN_VERBOSE_NC
        std::printf("NC   %-8s %-34s runtime %s \"%s\"\n", tname, label, kname(rt.kind), rt.s.data());
        #endif
        return;
    }
    if (ce.kind == 0 && rt.kind != 0)
    {
        ++n_const_noerr;
        std::printf("CONST-NOERR %-8s %-34s runtime %s \"%s\"\n", tname, label, kname(rt.kind), rt.s.data());
        return;
    }
    if (ce.kind != rt.kind)
    {
        ++n_diff_type;
        std::printf("TYPE %-8s %-34s constant %s \"%s\" | runtime %s \"%s\"\n", tname, label, kname(ce.kind), ce.s.data(), kname(rt.kind), rt.s.data());
        return;
    }
    if (std::strcmp(ce.s.data(), rt.s.data()) != 0)
    {
        ++n_diff_msg;
        std::printf("MSG  %-8s %-34s constant \"%s\" | runtime \"%s\"\n", tname, label, ce.s.data(), rt.s.data());
    }
    #ifdef SN_VERBOSE_OK
    else
    {
        std::printf("OK   %-8s %-34s %s \"%s\"\n", tname, label, kname(ce.kind), ce.s.data());
    }
    #endif
}

#define CASE2(label, op, A, B)                                                         \
    do                                                                                 \
    {                                                                                  \
        constexpr auto ce {sn_ce<[] { return capture(op, A, B); }>()};                 \
        const auto rt {capture(op, sn::opaque(A), sn::opaque(B))};                     \
        report(tname, label, ce, rt);                                                  \
    } while (false)

#define CASE1(label, op, A)                                                            \
    do                                                                                 \
    {                                                                                  \
        constexpr auto ce {sn_ce<[] { return capture(op, A); }>()};                    \
        const auto rt {capture(op, sn::opaque(A))};                                    \
        report(tname, label, ce, rt);                                                  \
    } while (false)

#define OP2(expr) [](auto x, auto y) { return (expr); }
#define OP1(expr) [](auto x) { return (expr); }

template <typename T>
constexpr T tmax() { return std::numeric_limits<T>::max(); }
template <typename T>
constexpr T tmin() { return std::numeric_limits<T>::min(); }

template <typename T, typename B>
void run_common(const char* tname)
{
    using P = overflow_policy;
    CASE2("a + b over", OP2(x + y), tmax<T>(), T {B {1}});
    CASE2("a * b over", OP2(x * y), tmax<T>(), T {B {2}});
    CASE2("a / 0", OP2(x / y), T {B {1}}, T {B {0}});
    CASE2("a % 0", OP2(x % y), T {B {1}}, T {B {0}});
    CASE2("a += b over", OP2(x += y), tmax<T>(), T {B {1}});
    CASE2("a *= b over", OP2(x *= y), tmax<T>(), T {B {2}});
    CASE2("a /= 0", OP2(x /= y), T {B {1}}, T {B {0}});
    CASE2("a %= 0", OP2(x %= y), T {B {1}}, T {B {0}});
    CASE2("add<throw> over", OP2(bsn::add<P::throw_exception>(x, y)), tmax<T>(), T {B {1}});
    CASE2("mul<throw> over", OP2(bsn::mul<P::throw_exception>(x, y)), tmax<T>(), T {B {2}});
    CASE2("div<throw> a / 0", OP2(bsn::div<P::throw_exception>(x, y)), T {B {1}}, T {B {0}});
    CASE2("mod<throw> a % 0", OP2(bsn::mod<P::throw_exception>(x, y)), T {B {1}}, T {B {0}});
    CASE2("saturating_div a / 0", OP2(saturating_div(x, y)), T {B {1}}, T {B {0}});
    CASE2("saturating_mod a % 0", OP2(saturating_mod(x, y)), T {B {1}}, T {B {0}});
    CASE2("overflowing_div a / 0", OP2(overflowing_div(x, y)), T {B {1}}, T {B {0}});
    CASE2("overflowing_mod a % 0", OP2(overflowing_mod(x, y)), T {B {1}}, T {B {0}});
    CASE1("++a at max", OP1(++x), tmax<T>());
    CASE1("a++ at max", OP1(x++), tmax<T>());
    CASE1("--a at min", OP1(--x), tmin<T>());
    CASE1("a-- at min", OP1(x--), tmin<T>());
}

template <typename T, typename B>
void run_unsigned(const char* tname)
{
    using P = overflow_policy;
    run_common<T, B>(tname);
    CASE2("a - b under", OP2(x - y), T {B {0}}, T {B {1}});
    CASE2("a -= b under", OP2(x -= y), T {B {0}}, T {B {1}});
    CASE2("sub<throw> under", OP2(bsn::sub<P::throw_exception>(x, y)), T {B {0}}, T {B {1}});
    CASE2("a << width", OP2(x << y), T {B {1}}, T {B {200}});
    CASE2("a >> width", OP2(x >> y), T {B {1}}, T {B {200}});
    CASE2("a <<= width", OP2(x <<= y), T {B {1}}, T {B {200}});
    CASE2("shl<throw>", OP2(bsn::shl<P::throw_exception>(x, y)), T {B {1}}, T {B {200}});
}

template <typename T, typename B>
void run_signed(const char* tname)
{
    using P = overflow_policy;
    run_common<T, B>(tname);
    CASE2("a + b under", OP2(x + y), tmin<T>(), T {B {-1}});
    CASE2("a - b over", OP2(x - y), tmax<T>(), T {B {-1}});
    CASE2("a - b under", OP2(x - y), tmin<T>(), T {B {1}});
    CASE2("a * b under", OP2(x * y), tmin<T>(), T {B {2}});
    CASE2("a * b over (neg*neg)", OP2(x * y), tmin<T>(), T {B {-1}});
    CASE2("MIN / -1", OP2(x / y), tmin<T>(), T {B {-1}});
    CASE2("MIN % -1", OP2(x % y), tmin<T>(), T {B {-1}});
    CASE2("MIN /= -1", OP2(x /= y), tmin<T>(), T {B {-1}});
    CASE2("MIN %= -1", OP2(x %= y), tmin<T>(), T {B {-1}});
    CASE2("a += b under", OP2(x += y), tmin<T>(), T {B {-1}});
    CASE2("a -= b over", OP2(x -= y), tmax<T>(), T {B {-1}});
    CASE2("a -= b under", OP2(x -= y), tmin<T>(), T {B {1}});
    CASE2("a *= b under", OP2(x *= y), tmin<T>(), T {B {2}});
    CASE2("add<throw> under", OP2(bsn::add<P::throw_exception>(x, y)), tmin<T>(), T {B {-1}});
    CASE2("sub<throw> over", OP2(bsn::sub<P::throw_exception>(x, y)), tmax<T>(), T {B {-1}});
    CASE2("sub<throw> under", OP2(bsn::sub<P::throw_exception>(x, y)), tmin<T>(), T {B {1}});
    CASE2("mul<throw> under", OP2(bsn::mul<P::throw_exception>(x, y)), tmin<T>(), T {B {2}});
    CASE2("div<throw> MIN / -1", OP2(bsn::div<P::throw_exception>(x, y)), tmin<T>(), T {B {-1}});
    CASE2("mod<throw> MIN % -1", OP2(bsn::mod<P::throw_exception>(x, y)), tmin<T>(), T {B {-1}});
    CASE2("overflowing_div MIN / -1 (no error)", OP2(overflowing_div(x, y)), tmin<T>(), T {B {-1}});
    CASE1("-MIN", OP1(-x), tmin<T>());
}

// sat forms: only / and % by zero throw
template <typename T, typename B>
void run_sat(const char* tname)
{
    CASE2("sat a / 0", OP2(x / y), T {B {1}}, T {B {0}});
    CASE2("sat a % 0", OP2(x % y), T {B {1}}, T {B {0}});
    CASE2("sat a /= 0", OP2(x /= y), T {B {1}}, T {B {0}});
    CASE2("sat a %= 0", OP2(x %= y), T {B {1}}, T {B {0}});
}

int main()
{
    using uint128_t = boost::int128::uint128;
    using int128_t = boost::int128::int128;

    run_unsigned<u8, std::uint8_t>("u8");
    run_unsigned<u16, std::uint16_t>("u16");
    run_unsigned<u32, std::uint32_t>("u32");
    run_unsigned<u64, std::uint64_t>("u64");
    run_unsigned<u128, uint128_t>("u128");
    run_signed<i8, std::int8_t>("i8");
    run_signed<i16, std::int16_t>("i16");
    run_signed<i32, std::int32_t>("i32");
    run_signed<i64, std::int64_t>("i64");
    run_signed<i128, int128_t>("i128");
    run_sat<sat_u8, std::uint8_t>("sat_u8");
    run_sat<sat_u16, std::uint16_t>("sat_u16");
    run_sat<sat_u32, std::uint32_t>("sat_u32");
    run_sat<sat_u64, std::uint64_t>("sat_u64");
    run_sat<sat_u128, uint128_t>("sat_u128");
    run_sat<sat_i8, std::int8_t>("sat_i8");
    run_sat<sat_i16, std::int16_t>("sat_i16");
    run_sat<sat_i32, std::int32_t>("sat_i32");
    run_sat<sat_i64, std::int64_t>("sat_i64");
    run_sat<sat_i128, int128_t>("sat_i128");

    std::printf("cases %d, not constant %d, type differs %d, message differs %d, constant without error %d\n",
                n_cases, n_not_const, n_diff_type, n_diff_msg, n_const_noerr);
    return (n_diff_type + n_diff_msg + n_const_noerr) != 0 ? 1 : 0;
}
