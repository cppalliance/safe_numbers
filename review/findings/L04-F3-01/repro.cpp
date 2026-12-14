// L04-F3-01: gcd and lcm call std::gcd and std::lcm outside those functions' preconditions.
//
// Part 1, constant evaluation: constant evaluation rejects core-language undefined behavior, so a
//         call with a representable result that is not a constant expression did not complete.
// Part 2, runtime: every call runs in a forked child with operands the optimizer cannot see. The
//         child must return the exact result, or report an error to its caller. A child that is
//         killed by a signal (a sanitizer report, or the libstdc++ assertion that GCC enables at
//         -O0) or that returns another value violates C.NUM.GCD.1 / C.NUM.LCM.1.
//
// The reproducer itself performs no undefined operation: it only calls gcd and lcm.
//
// Built with -DSN_CONSTANT_SIDE this TU is one constexpr initializer of gcd(i32{MIN}, i32{6})
// (exact result 2), so that run.sh can show the compiler's reason for rejecting it.

#if defined(SN_CONSTANT_SIDE)

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <limits>

using namespace boost::safe_numbers;

constexpr auto r {gcd(i32 {std::numeric_limits<std::int32_t>::min()}, i32 {6})};

int main()
{
    return static_cast<std::int32_t>(r) == 2 ? 0 : 1;
}

#else

#include <boost/safe_numbers.hpp>
#include "oracle/constexpr_probe.hpp"
#include "oracle/exit_probe.hpp"
#include "oracle/opaque.hpp"
#include <cstdint>
#include <cstdio>
#include <exception>
#include <limits>
#include <string>

using namespace boost::safe_numbers;

static int violations {};
static int setup {};

template <class T>
constexpr auto mn() -> T
{
    return T {std::numeric_limits<typename T::basis_type>::min()};
}

template <class T>
constexpr auto k(const long long v) -> T
{
    return T {static_cast<typename T::basis_type>(v)};
}

template <class T>
auto rt(const T v) -> T
{
    return T {sn::opaque(static_cast<typename T::basis_type>(v))};
}

#define CE_CHECK(call, exact)                                                                              \
    if (!SN_IS_CONSTANT(call))                                                                             \
    {                                                                                                      \
        ++violations;                                                                                      \
        std::printf("VIOLATION: constant evaluation: " #call " is not a constant expression, although its " \
                    "exact result " exact " is representable\n");                                          \
    }

// The child prints the value it got. expected is the exact result, or "" when the exact result
// is not representable (then any returned value is a violation).
template <class F>
void rt_check(const char* call, const char* expected, F f)
{
    const auto r {sn::run_in_child([&f]
    {
        try
        {
            const auto v {f()};
            std::printf("returned %lld\n", static_cast<long long>(v));
        }
        catch (const std::exception& e)
        {
            std::printf("threw %s\n", e.what());
        }
    })};

    std::string first {r.out.substr(0, r.out.find('\n'))};
    if (r.how == sn::child_end::signaled)
    {
        ++violations;
        std::printf("VIOLATION: runtime: %s is terminated by signal %d: %s\n", call, r.sig, first.c_str());
        return;
    }
    if (r.how != sn::child_end::returned)
    {
        ++setup;
        std::printf("SETUP: runtime: %s: child ended as %s\n", call, r.describe().c_str());
        return;
    }
    if (first.rfind("threw ", 0) == 0)
    {
        // An error that reaches the caller is a conforming response for a result that does not fit
        if (std::string {expected}.empty())
        {
            std::printf("ok: runtime: %s reports an error: %s\n", call, first.c_str());
        }
        else
        {
            ++violations;
            std::printf("VIOLATION: runtime: %s (exact result %s) %s\n", call, expected, first.c_str());
        }
        return;
    }
    const std::string want {std::string {"returned "} + expected};
    if (std::string {expected}.empty())
    {
        ++violations;
        std::printf("VIOLATION: runtime: %s %s with no error, although the exact result is not representable\n", call, first.c_str());
    }
    else if (first != want)
    {
        ++violations;
        std::printf("VIOLATION: runtime: %s %s, expected %s\n", call, first.c_str(), expected);
    }
    else
    {
        std::printf("ok: runtime: %s %s\n", call, first.c_str());
    }
}

int main()
{
    // Controls: the probe works, and ordinary inputs are constant expressions
    if (!SN_IS_CONSTANT(gcd(i32 {-12}, i32 {18})) || !SN_IS_CONSTANT(lcm(u32 {4U}, u32 {6U})) ||
        !SN_IS_CONSTANT(gcd(mn<i32>() + i32 {1}, i32 {6})) || !SN_IS_CONSTANT(gcd(mn<i64>() + i64 {1}, i64 {6})) ||
        SN_IS_CONSTANT(i32 {1} / i32 {0}))
    {
        ++setup;
        std::printf("SETUP: a control of the constant-evaluation probe failed\n");
    }

    // Part 1. An operand equal to MIN, exact result representable: gcd(-2^31, 6) == 2.
    CE_CHECK(gcd(mn<i32>(), k<i32>(6)), "2")
    CE_CHECK(gcd(k<i32>(6), mn<i32>()), "2")
    CE_CHECK(gcd(mn<i64>(), k<i64>(6)), "2")
    CE_CHECK(gcd(k<i64>(-10), mn<i64>()), "2")
    CE_CHECK(gcd(mn<sat_i32>(), k<sat_i32>(6)), "2")
    CE_CHECK(lcm(mn<i32>(), k<i32>(0)), "0")
    CE_CHECK(lcm(k<i64>(0), mn<i64>()), "0")
    std::fflush(stdout);

    // Part 2a. The same calls with runtime operands.
    rt_check("gcd(i8{-128}, i8{6})", "2", [] { return static_cast<std::int8_t>(gcd(rt(mn<i8>()), rt(k<i8>(6)))); });
    rt_check("gcd(i16{-32768}, i16{6})", "2", [] { return static_cast<std::int16_t>(gcd(rt(mn<i16>()), rt(k<i16>(6)))); });
    rt_check("gcd(i32{-2147483648}, i32{6})", "2", [] { return static_cast<std::int32_t>(gcd(rt(mn<i32>()), rt(k<i32>(6)))); });
    rt_check("gcd(i32{6}, i32{-2147483648})", "2", [] { return static_cast<std::int32_t>(gcd(rt(k<i32>(6)), rt(mn<i32>()))); });
    rt_check("gcd(i64{MIN}, i64{6})", "2", [] { return static_cast<std::int64_t>(gcd(rt(mn<i64>()), rt(k<i64>(6)))); });
    rt_check("lcm(i32{-2147483648}, i32{0})", "0", [] { return static_cast<std::int32_t>(lcm(rt(mn<i32>()), rt(k<i32>(0)))); });
    rt_check("lcm(i64{0}, i64{MIN})", "0", [] { return static_cast<std::int64_t>(lcm(rt(k<i64>(0)), rt(mn<i64>()))); });

    // Part 2b. A least common multiple that does not fit the type (lead D-23): lcm(65536, 65537) == 4295032832.
    rt_check("lcm(u32{65536}, u32{65537})", "", [] { return static_cast<std::uint32_t>(lcm(rt(k<u32>(65536)), rt(k<u32>(65537)))); });
    rt_check("lcm(u8{16}, u8{17})", "", [] { return static_cast<std::uint8_t>(lcm(rt(k<u8>(16)), rt(k<u8>(17)))); });
    rt_check("lcm(i32{46341}, i32{46342})", "", [] { return static_cast<std::int32_t>(lcm(rt(k<i32>(46341)), rt(k<i32>(46342)))); });
    // and a greatest common divisor that does not fit: gcd(-2^31, 0) == 2^31
    rt_check("gcd(i32{-2147483648}, i32{0})", "", [] { return static_cast<std::int32_t>(gcd(rt(mn<i32>()), rt(k<i32>(0)))); });

    // The 128-bit forms (Boost.Int128 functions): no abort and no sanitizer report, but a result
    // that does not fit also comes back with no error. lcm(2^64, 2^64 + 1) == 2^128 + 2^64.
    rt_check("high 64 bits of lcm(u128{2^64}, u128{2^64 + 1})", "", []
    {
        const u128 a {sn::opaque(boost::int128::uint128 {1U, 0U})};
        const u128 b {sn::opaque(boost::int128::uint128 {1U, 1U})};
        return static_cast<std::uint64_t>(static_cast<boost::int128::uint128>(lcm(a, b)).high);
    });
    // gcd(-2^127, 0) == 2^127
    rt_check("sign of gcd(i128{MIN}, i128{0})", "", []
    {
        const i128 a {sn::opaque(std::numeric_limits<boost::int128::int128>::min())};
        const i128 b {sn::opaque(boost::int128::int128 {0})};
        return gcd(a, b) < b ? -1 : 1;
    });

    // Controls at runtime
    rt_check("control gcd(i32{-12}, i32{18})", "6", [] { return static_cast<std::int32_t>(gcd(rt(k<i32>(-12)), rt(k<i32>(18)))); });
    rt_check("control lcm(u32{4}, u32{6})", "12", [] { return static_cast<std::uint32_t>(lcm(rt(k<u32>(4)), rt(k<u32>(6)))); });
    rt_check("control gcd(i32{-2147483647}, i32{6})", "1", [] { return static_cast<std::int32_t>(gcd(rt(mn<i32>() + i32 {1}), rt(k<i32>(6)))); });

    // What constant evaluation does with the lcm that does not fit (information, not judged here)
    std::printf("info: constant evaluation: lcm(u32{65536}, u32{65537}) is%s a constant expression\n",
                SN_IS_CONSTANT(lcm(u32 {65536U}, u32 {65537U})) ? "" : " not");

    if (setup != 0)
    {
        return 2;
    }
    std::printf("%d violation(s)\n", violations);
    return violations == 0 ? 0 : 1;
}

#endif // SN_CONSTANT_SIDE
