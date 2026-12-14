// L04-F3 H2: vectors of strict element types, and simd::strict_* on other element types,
// must end in std::exit(EXIT_FAILURE) on an error lane (C.SIMD.POLICY.1, C.POLICY.STRICT.1)
// and equal the scalar loop otherwise. Error inputs run in forked children.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include "oracle/opaque.hpp"
#include "oracle/exit_probe.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace boost::safe_numbers;

static int g_cases {0};
static int g_bad {0};

template <class T, int N>
auto lanes_with(const int p, const typename T::basis_type bad, const typename T::basis_type other) -> simd::vec<T, N>
{
    using B = typename T::basis_type;
    std::array<B, static_cast<std::size_t>(N)> a {};
    for (int i {0}; i < N; ++i)
    {
        a[static_cast<std::size_t>(i)] = sn::opaque(i == p ? bad : static_cast<B>(other + static_cast<B>(i)));
    }
    return simd::vec<T, N> {a};
}

template <class F>
void must_exit(const char* type, const char* form, const int p, F f)
{
    ++g_cases;
    const auto r {sn::run_in_child(f)};
    if (r.how != sn::child_end::exited || r.code != EXIT_FAILURE || !r.out.empty())
    {
        ++g_bad;
        std::printf("VIOLATION: %s %s lane %d: expected exit(EXIT_FAILURE) with no output, got %s, output \"%s\"\n",
                    type, form, p, r.describe().c_str(), r.out.c_str());
    }
}

template <class V>
void sink(const V& v)
{
    using A = std::array<typename V::basis_type, static_cast<std::size_t>(V::size())>;
    const auto a {static_cast<A>(v)};
    for (const auto x : a)
    {
        std::printf("%lld ", static_cast<long long>(x));
    }
    std::printf("\n");
}

template <class T, class ST, int N>
void run(const char* name)
{
    using B = typename T::basis_type;
    using SV = simd::vec<ST, N>;
    constexpr bool sgn {std::numeric_limits<B>::is_signed};
    constexpr B bmax {std::numeric_limits<B>::max()};
    constexpr B bmin {std::numeric_limits<B>::min()};
    constexpr int n {std::numeric_limits<B>::digits};
    const auto one_s {[] { return SV {ST {sn::opaque(static_cast<B>(1))}}; }};
    const auto two_s {[] { return SV {ST {sn::opaque(static_cast<B>(2))}}; }};

    for (int p {0}; p < N; ++p)
    {
        // strict element type: operators
        must_exit(name, "strict vec +", p, [&] { sink(lanes_with<ST, N>(p, bmax, 10) + one_s()); });
        must_exit(name, "strict vec -", p, [&] { sink(lanes_with<ST, N>(p, bmin, 10) - one_s()); });
        must_exit(name, "strict vec *", p, [&] { sink(lanes_with<ST, N>(p, bmax, 10) * two_s()); });
        must_exit(name, "strict vec /", p, [&] { sink(lanes_with<ST, N>(p, 20, 30) / lanes_with<ST, N>(p, 0, 2)); });
        must_exit(name, "strict vec %", p, [&] { sink(lanes_with<ST, N>(p, 20, 30) % lanes_with<ST, N>(p, 0, 2)); });
        must_exit(name, "strict vec +=", p, [&] { auto v {lanes_with<ST, N>(p, bmax, 10)}; v += one_s(); sink(v); });
        must_exit(name, "strict vec *= T", p, [&] { auto v {lanes_with<ST, N>(p, bmax, 10)}; v *= ST {sn::opaque(static_cast<B>(2))}; sink(v); });
        must_exit(name, "strict vec ++", p, [&] { auto v {lanes_with<ST, N>(p, bmax, 10)}; ++v; sink(v); });
        must_exit(name, "strict vec post++", p, [&] { auto v {lanes_with<ST, N>(p, bmax, 10)}; sink(v++); });
        must_exit(name, "strict vec --", p, [&] { auto v {lanes_with<ST, N>(p, bmin, 10)}; --v; sink(v); });
        must_exit(name, "strict vec post--", p, [&] { auto v {lanes_with<ST, N>(p, bmin, 10)}; sink(v--); });
        // simd::strict_* and op<strict> on throwing elements
        must_exit(name, "strict_add", p, [&] { sink(simd::strict_add(lanes_with<T, N>(p, bmax, 10), lanes_with<T, N>(p, 1, 1))); });
        must_exit(name, "strict_sub", p, [&] { sink(simd::strict_sub(lanes_with<T, N>(p, bmin, 10), lanes_with<T, N>(p, 1, 1))); });
        must_exit(name, "strict_mul", p, [&] { sink(simd::strict_mul(lanes_with<T, N>(p, bmax, 10), lanes_with<T, N>(p, 2, 1))); });
        must_exit(name, "strict_div", p, [&] { sink(simd::strict_div(lanes_with<T, N>(p, 20, 30), lanes_with<T, N>(p, 0, 2))); });
        must_exit(name, "strict_mod", p, [&] { sink(simd::strict_mod(lanes_with<T, N>(p, 20, 30), lanes_with<T, N>(p, 0, 2))); });
        must_exit(name, "add<strict>", p, [&] { sink(simd::add<overflow_policy::strict>(lanes_with<T, N>(p, bmax, 10), lanes_with<T, N>(p, 1, 1))); });
        must_exit(name, "div<strict>", p, [&] { sink(simd::div<overflow_policy::strict>(lanes_with<T, N>(p, 20, 30), lanes_with<T, N>(p, 0, 2))); });
        if constexpr (sgn)
        {
            must_exit(name, "strict vec MIN / -1", p, [&] { sink(lanes_with<ST, N>(p, bmin, 30) / lanes_with<ST, N>(p, static_cast<B>(-1), 2)); });
            must_exit(name, "strict vec MIN % -1", p, [&] { sink(lanes_with<ST, N>(p, bmin, 30) % lanes_with<ST, N>(p, static_cast<B>(-1), 2)); });
            must_exit(name, "strict vec -MIN", p, [&] { sink(-lanes_with<ST, N>(p, bmin, 30)); });
            must_exit(name, "strict vec MIN * -1", p, [&] { sink(lanes_with<ST, N>(p, bmin, 30) * SV {ST {sn::opaque(static_cast<B>(-1))}}); });
            must_exit(name, "strict_div MIN / -1", p, [&] { sink(simd::strict_div(lanes_with<T, N>(p, bmin, 30), lanes_with<T, N>(p, static_cast<B>(-1), 2))); });
            must_exit(name, "strict_mod MIN % -1", p, [&] { sink(simd::strict_mod(lanes_with<T, N>(p, bmin, 30), lanes_with<T, N>(p, static_cast<B>(-1), 2))); });
        }
        else
        {
            must_exit(name, "strict vec << (1, N-1)", p, [&] { sink(lanes_with<ST, N>(p, 1, 1) << lanes_with<ST, N>(p, static_cast<B>(n - 1), 1)); });
            must_exit(name, "strict vec << N", p, [&] { sink(lanes_with<ST, N>(p, 0, 1) << lanes_with<ST, N>(p, static_cast<B>(n), 1)); });
            must_exit(name, "strict vec >> N", p, [&] { sink(lanes_with<ST, N>(p, 9, 16) >> lanes_with<ST, N>(p, static_cast<B>(n), 1)); });
            must_exit(name, "strict vec >> MAX", p, [&] { sink(lanes_with<ST, N>(p, 9, 16) >> lanes_with<ST, N>(p, bmax, 1)); });
            must_exit(name, "strict vec <<=", p, [&] { auto v {lanes_with<ST, N>(p, bmax, 1)}; v <<= one_s(); sink(v); });
            must_exit(name, "strict_shl", p, [&] { sink(simd::strict_shl(lanes_with<T, N>(p, bmax, 1), lanes_with<T, N>(p, 1, 1))); });
            must_exit(name, "strict_shr", p, [&] { sink(simd::strict_shr(lanes_with<T, N>(p, 9, 16), lanes_with<T, N>(p, static_cast<B>(n + 1), 1))); });
            must_exit(name, "shl<strict>", p, [&] { sink(simd::shl<overflow_policy::strict>(lanes_with<T, N>(p, bmax, 1), lanes_with<T, N>(p, 1, 1))); });
        }
    }

    // success inputs: lane values equal the scalar strict operation
    const auto a {lanes_with<ST, N>(0, 40, 41)};
    const auto b {lanes_with<ST, N>(0, 3, 2)};
    const auto chk {[&](const char* form, const SV& got, auto scalar)
    {
        ++g_cases;
        for (int i {0}; i < N; ++i)
        {
            if (!(got[i] == scalar(a[i], b[i])))
            {
                ++g_bad;
                std::printf("VIOLATION: %s %s lane %d differs from the scalar strict operation\n", name, form, i);
            }
        }
    }};
    chk("+", a + b, [](ST x, ST y) { return x + y; });
    chk("-", a - b, [](ST x, ST y) { return x - y; });
    chk("*", b * two_s(), [](ST, ST y) { return y * ST {static_cast<B>(2)}; });
    chk("/", a / b, [](ST x, ST y) { return x / y; });
    chk("%", a % b, [](ST x, ST y) { return x % y; });
}

int main()
{
    run<u8, strict_u8, 4>("u8");
    run<u16, strict_u16, 4>("u16");
    run<u32, strict_u32, 4>("u32");
    run<u64, strict_u64, 4>("u64");
    run<i8, strict_i8, 4>("i8");
    run<i16, strict_i16, 4>("i16");
    run<i32, strict_i32, 4>("i32");
    run<i64, strict_i64, 4>("i64");
    run<u8, strict_u8, 16>("u8x16");
    run<i32, strict_i32, 3>("i32x3");
    run<u64, strict_u64, 1>("u64x1");
    std::printf("cases %d bad %d\n", g_cases, g_bad);
    std::printf("%s\n", g_bad == 0 ? "RESULT: clean" : "RESULT: PROBLEMS");
    return g_bad == 0 ? 0 : 1;
}
