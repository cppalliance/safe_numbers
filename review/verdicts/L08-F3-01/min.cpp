// L08-F3-01, minimized by the validator. No harness header.
//
// One source, built twice (-DPART=1 and -DPART=2) and linked into one program. See run-min.sh.
// The functions of the two parts are ordinary functions with different names.
//   pass:   one part passes {10, 11, ...} as simd::vec<u32, N> by value to a function of the
//           other part, which returns the builtin sum of the lanes. Expected 46 (N = 4), 108 (N = 8).
//   sum:    each part adds {10, 10, ...} + {0, 1, ...} inside one function and returns the builtin
//           sum of the lanes. No vector crosses a unit boundary. Expected 46 and 108.
//   throws: each part runs {10, ..., 10, max} += {1, ..., 1} inside one function. No vector
//           crosses a unit boundary. Expected std::overflow_error.
// Returns 0 when every check gives the documented result, 1 otherwise.

#include <boost/safe_numbers/simd.hpp>

#include <cstdint>
#include <cstdio>
#include <stdexcept>

#ifndef PART
#  error "build with -DPART=1 and -DPART=2"
#endif

using namespace boost::safe_numbers;

#if PART == 1
#  define NAME(x) x##_p1
#  define OTHER(x) x##_p2
#else
#  define NAME(x) x##_p2
#  define OTHER(x) x##_p1
#endif

constexpr long long threw_overflow {-1};
constexpr long long threw_other {-2};
constexpr long long returned {-3};

// sizeof * 100 + alignof of simd::vec<u32, 8> in this part
unsigned NAME(layout)()
{
    return static_cast<unsigned>(sizeof(simd::vec<u32, 8>) * 100U + alignof(simd::vec<u32, 8>));
}

#define DEFINE_CHECKS(N)                                                                                               \
unsigned NAME(sum_lanes##N)(const simd::vec<u32, N> v)                                                                 \
{                                                                                                                      \
    unsigned sum {};                                                                                                   \
    for (int i {}; i < N; ++i)                                                                                         \
    {                                                                                                                  \
        sum += static_cast<std::uint32_t>(v[i]);                                                                       \
    }                                                                                                                  \
    return sum;                                                                                                        \
}                                                                                                                      \
                                                                                                                       \
unsigned OTHER(sum_lanes##N)(simd::vec<u32, N>);                                                                       \
                                                                                                                       \
long long NAME(pass##N)(const unsigned x)                                                                              \
{                                                                                                                      \
    const simd::vec<u32, N> v {[x](const auto i) { return u32 {x + static_cast<unsigned>(static_cast<int>(i))}; }};    \
    return OTHER(sum_lanes##N)(v);                                                                                     \
}                                                                                                                      \
                                                                                                                       \
long long NAME(sum##N)(const unsigned x)                                                                               \
{                                                                                                                      \
    try                                                                                                                \
    {                                                                                                                  \
        const simd::vec<u32, N> a {u32 {x}};                                                                           \
        const simd::vec<u32, N> b {[](const auto i) { return u32 {static_cast<std::uint32_t>(static_cast<int>(i))}; }}; \
        const auto c {a + b};                                                                                          \
        unsigned sum {};                                                                                               \
        for (int i {}; i < N; ++i)                                                                                     \
        {                                                                                                              \
            sum += static_cast<std::uint32_t>(c[i]);                                                                   \
        }                                                                                                              \
        return sum;                                                                                                    \
    }                                                                                                                  \
    catch (const std::overflow_error&)                                                                                 \
    {                                                                                                                  \
        return threw_overflow;                                                                                         \
    }                                                                                                                  \
    catch (...)                                                                                                        \
    {                                                                                                                  \
        return threw_other;                                                                                            \
    }                                                                                                                  \
}                                                                                                                      \
                                                                                                                       \
long long NAME(throws##N)(const unsigned x)                                                                            \
{                                                                                                                      \
    try                                                                                                                \
    {                                                                                                                  \
        simd::vec<u32, N> a {[x](const auto i) { return u32 {static_cast<int>(i) == N - 1 ? 0xFFFFFFFFU : x}; }};     \
        const simd::vec<u32, N> b {u32 {1U}};                                                                          \
        a += b;                                                                                                        \
        return returned;                                                                                               \
    }                                                                                                                  \
    catch (const std::overflow_error&)                                                                                 \
    {                                                                                                                  \
        return threw_overflow;                                                                                         \
    }                                                                                                                  \
    catch (...)                                                                                                        \
    {                                                                                                                  \
        return threw_other;                                                                                            \
    }                                                                                                                  \
}

DEFINE_CHECKS(4)
DEFINE_CHECKS(8)

#if PART == 2

unsigned layout_p1();
long long pass4_p1(unsigned);
long long pass8_p1(unsigned);
long long sum4_p1(unsigned);
long long sum8_p1(unsigned);
long long throws4_p1(unsigned);
long long throws8_p1(unsigned);

static int g_bad {};

static void expect(const char* what, const long long want, const long long got1, const long long got2)
{
    if (got1 != want || got2 != want)
    {
        ++g_bad;
        std::printf("VIOLATION: %s: expected %lld, part 1 gave %lld, part 2 gave %lld\n", what, want, got1, got2);
    }

    std::fflush(stdout);
}

int main()
{
    volatile unsigned vx {10U};
    const unsigned x {vx};

    std::printf("part 1 vec<u32, 8>: sizeof %u alignof %u; part 2: sizeof %u alignof %u (-1 overflow_error, -2 other exception, -3 no exception)\n",
                layout_p1() / 100U, layout_p1() % 100U, layout_p2() / 100U, layout_p2() % 100U);
    std::fflush(stdout);

    expect("sum4", 46, sum4_p1(x), sum4_p2(x));
    expect("sum8", 108, sum8_p1(x), sum8_p2(x));
    expect("throws4", threw_overflow, throws4_p1(x), throws4_p2(x));
    expect("throws8", threw_overflow, throws8_p1(x), throws8_p2(x));
    expect("pass4", 46, pass4_p1(x), pass4_p2(x));
    expect("pass8", 108, pass8_p1(x), pass8_p2(x));

    if (g_bad == 0)
    {
        std::puts("ok");
    }

    return g_bad != 0 ? 1 : 0;
}

#endif
