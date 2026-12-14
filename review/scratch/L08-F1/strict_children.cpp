// L08-F1: strict element vectors and strict_* / op<strict> on other element forms must end the
// process with EXIT_FAILURE when any lane fails, and must not return a value.

#include <boost/safe_numbers/simd.hpp>
#include "oracle/opaque.hpp"
#include "oracle/exit_probe.hpp"

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace bsn = boost::safe_numbers;
namespace simd = boost::safe_numbers::simd;
using namespace boost::safe_numbers;

static long g_cases {};
static long g_fail {};

template <class F>
void must_exit(const char* what, const char* type, const int n, const int lane, F f)
{
    ++g_cases;
    const auto r {sn::run_in_child([&f]
    {
        f();
        std::printf("returned\n");
    })};
    if (r.how != sn::child_end::exited || r.code != EXIT_FAILURE || !r.out.empty())
    {
        ++g_fail;
        std::printf("MISMATCH strict %s on %s N=%d lane=%d: %s\n", what, type, n, lane, r.describe().c_str());
    }
}

template <class T, class TS, int N>
void run(const char* type)
{
    using B = typename T::basis_type;
    using V = simd::vec<T, N>;   // throwing (or sat, handler) element
    using VS = simd::vec<TS, N>; // strict element
    constexpr auto n {static_cast<std::size_t>(N)};
    constexpr auto mx {std::numeric_limits<B>::max()};
    constexpr auto mn {std::numeric_limits<B>::min()};
    constexpr bool sgn {std::is_signed_v<B>};

    for (const int lane : {0, N / 2, N - 1})
    {
        std::array<B, n> ones {};
        ones.fill(static_cast<B>(1));
        auto big {ones};
        big[static_cast<std::size_t>(lane)] = mx;
        auto low {ones};
        low[static_cast<std::size_t>(lane)] = mn;
        auto zero {ones};
        zero[static_cast<std::size_t>(lane)] = static_cast<B>(0);
        auto two {ones};
        two[static_cast<std::size_t>(lane)] = static_cast<B>(2);
        auto neg1 {ones};
        neg1[static_cast<std::size_t>(lane)] = static_cast<B>(sgn ? -1 : 1);
        auto wide {ones};
        wide[static_cast<std::size_t>(lane)] = static_cast<B>(std::numeric_limits<B>::digits + (sgn ? 1 : 0));

#define BOTH(name, expr) \
        must_exit(name " (strict element)", type, N, lane, [&] { const VS a {sn::opaque(A)}; const VS b {sn::opaque(Bv)}; const auto r {expr}; std::printf("%d\n", static_cast<int>(static_cast<B>(r[0]) != 0)); })

#define FUNC(name, expr) \
        must_exit(name, type, N, lane, [&] { const V a {sn::opaque(A)}; const V b {sn::opaque(Bv)}; const auto r {expr}; std::printf("%d\n", static_cast<int>(static_cast<B>(r[0]) != 0)); })

        {
            const auto& A {big};
            const auto& Bv {ones};
            BOTH("a + b", a + b);
            FUNC("strict_add", strict_add(a, b));
            FUNC("add<strict>", add<overflow_policy::strict>(a, b));
            BOTH("++a", [](auto x) { ++x; return x; }(a));
            BOTH("a++", [](auto x) { x++; return x; }(a));
            BOTH("a += b", [](auto x, const auto& y) { x += y; return x; }(a, b));
        }
        {
            const auto& A {big};
            const auto& Bv {two};
            BOTH("a * b", a * b);
            FUNC("strict_mul", strict_mul(a, b));
            FUNC("mul<strict>", mul<overflow_policy::strict>(a, b));
        }
        {
            const auto& A {low};
            const auto& Bv {ones};
            if (sgn || lane >= 0)
            {
                // unsigned: 0 - 1 in the chosen lane (low holds 0 there); signed: min - 1
                BOTH("a - b", a - b);
                FUNC("strict_sub", strict_sub(a, b));
                FUNC("sub<strict>", sub<overflow_policy::strict>(a, b));
                BOTH("--a", [](auto x) { --x; return x; }(a));
                BOTH("a--", [](auto x) { x--; return x; }(a));
            }
        }
        {
            const auto& A {big};
            const auto& Bv {zero};
            BOTH("a / b", a / b);
            BOTH("a % b", a % b);
            FUNC("strict_div", strict_div(a, b));
            FUNC("strict_mod", strict_mod(a, b));
            FUNC("div<strict>", div<overflow_policy::strict>(a, b));
            FUNC("mod<strict>", mod<overflow_policy::strict>(a, b));
        }
        if constexpr (sgn)
        {
            const auto& A {low};
            const auto& Bv {neg1};
            BOTH("min / -1", a / b);
            BOTH("min % -1", a % b);
            BOTH("-min", -a);
            FUNC("strict_div min / -1", strict_div(a, b));
            FUNC("strict_mod min % -1", strict_mod(a, b));
        }
        else
        {
            {
                const auto& A {ones};
                const auto& Bv {wide};
                BOTH("a << digits", a << b);
                BOTH("a >> digits", a >> b);
                FUNC("strict_shl", strict_shl(a, b));
                FUNC("strict_shr", strict_shr(a, b));
            }
            {
                const auto& A {big};
                const auto& Bv {ones};
                BOTH("max << 1", a << b);
                FUNC("strict_shl max << 1", strict_shl(a, b));
            }
        }

#undef BOTH
#undef FUNC
    }
}

struct ret_h
{
    template <class X>
    auto on_error(const bsn::error_kind, const X value, const char*) const noexcept -> X
    {
        return value;
    }
};

#define RUN_ALL(T, N) \
    run<T, strict_##T, N>(#T); \
    run<sat_##T, strict_##T, N>("sat_" #T); \
    run<basic_##T<ret_h>, strict_##T, N>("basic_" #T "<handler>")

int main()
{
    RUN_ALL(u8, 1); RUN_ALL(u8, 5); RUN_ALL(u8, 16);
    RUN_ALL(u16, 3); RUN_ALL(u16, 8);
    RUN_ALL(u32, 1); RUN_ALL(u32, 4); RUN_ALL(u32, 7);
    RUN_ALL(u64, 2); RUN_ALL(u64, 3);
    RUN_ALL(i8, 1); RUN_ALL(i8, 5); RUN_ALL(i8, 16);
    RUN_ALL(i16, 3); RUN_ALL(i16, 8);
    RUN_ALL(i32, 1); RUN_ALL(i32, 4); RUN_ALL(i32, 7);
    RUN_ALL(i64, 2); RUN_ALL(i64, 3);

    std::printf("TOTAL cases=%ld mismatches=%ld\n", g_cases, g_fail);
    return g_fail == 0 ? 0 : 1;
}
