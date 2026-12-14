// Built twice with different flags: -DPART=1 and -DPART=2 (PART 2 has main).
// Each part uses simd::vec only inside its own functions: no vector crosses a TU boundary.
#include <boost/safe_numbers/simd.hpp>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

// The wrapping handler of policies.adoc: the fallback (wrapped value) becomes the result
struct wrapping
{
    template <typename B>
    constexpr auto on_error(error_kind, const B fallback, const char*) const noexcept -> B
    {
        return fallback;
    }
};

using w32 = basic_u32<wrapping>;

#if PART == 1
#  define NAME(x) x##_part1
#else
#  define NAME(x) x##_part2
#endif

const char* NAME(backend)()
{
#ifdef BOOST_SAFE_NUMBERS_HAS_STD_SIMD
    return "std::simd";
#else
    return "array";
#endif
}

// The functions below are ordinary functions with different names in each part, so the
// only entities the two parts share are the library's own templates.

// Sum of the lanes of (x + i) for i = 0 ... N - 1: no lane fails
#define DEFINE_SUM(N)                                                                                                  \
unsigned NAME(sum##N)(unsigned x)                                                                                      \
{                                                                                                                      \
    const simd::vec<u32, N> a {u32 {x}};                                                                               \
    const simd::vec<u32, N> b {[](const auto i) { return u32 {static_cast<std::uint32_t>(static_cast<int>(i))}; }};   \
    const auto c {a + b};                                                                                              \
    return static_cast<std::uint32_t>(simd::reduce(c));                                                                \
}

// Lane i is x + i, except the last lane, which is max + 1 and wraps to 0 through the handler.
// Returns the sum of the lanes computed with builtin arithmetic.
#define DEFINE_WRAP(N)                                                                                                 \
unsigned NAME(wrap##N)(unsigned x)                                                                                     \
{                                                                                                                      \
    const simd::vec<w32, N> a {[x](const auto i) { return w32 {static_cast<int>(i) == N - 1 ? 0xFFFFFFFFU : x + static_cast<unsigned>(static_cast<int>(i))}; }}; \
    const simd::vec<w32, N> b {[](const auto i) { return w32 {static_cast<int>(i) == N - 1 ? 1U : 0U}; }};            \
    const auto c {a + b};                                                                                              \
    unsigned sum {};                                                                                                   \
    for (int i {}; i < N; ++i)                                                                                         \
    {                                                                                                                  \
        sum += static_cast<std::uint32_t>(c[i]);                                                                       \
    }                                                                                                                  \
    return sum;                                                                                                        \
}

// The last lane is max + 1: must throw std::overflow_error
#define DEFINE_THROWS(N)                                                                                               \
int NAME(throws##N)(unsigned x)                                                                                        \
{                                                                                                                      \
    simd::vec<u32, N> a {[x](const auto i) { return u32 {static_cast<int>(i) == N - 1 ? 0xFFFFFFFFU : x}; }};         \
    const simd::vec<u32, N> b {u32 {1U}};                                                                              \
    try                                                                                                                \
    {                                                                                                                  \
        a += b;                                                                                                        \
    }                                                                                                                  \
    catch (const std::overflow_error&)                                                                                 \
    {                                                                                                                  \
        return 1;                                                                                                      \
    }                                                                                                                  \
    catch (...)                                                                                                        \
    {                                                                                                                  \
        return 2;                                                                                                      \
    }                                                                                                                  \
    return 0;                                                                                                          \
}

DEFINE_SUM(4)
DEFINE_SUM(8)
DEFINE_WRAP(4)
DEFINE_WRAP(8)
DEFINE_THROWS(4)
DEFINE_THROWS(8)

#if PART == 2
const char* backend_part1();
unsigned sum4_part1(unsigned);
unsigned sum8_part1(unsigned);
unsigned wrap4_part1(unsigned);
unsigned wrap8_part1(unsigned);
int throws4_part1(unsigned);
int throws8_part1(unsigned);

static int g_bad {};

static void check(const char* what, const unsigned want, const unsigned p1, const unsigned p2)
{
    if (p1 != want || p2 != want)
    {
        ++g_bad;
        std::printf("VIOLATION: %s: expected %u, part 1 returned %u, part 2 returned %u\n", what, want, p1, p2);
    }
}

int main()
{
    volatile unsigned vx {10U};
    const unsigned x {vx};

    std::printf("part 1 backend: %s, part 2 backend: %s\n", backend_part1(), backend_part2());
    std::fflush(stdout);

    check("sum of the lanes of vec<u32, 4>{x} + {0, 1, 2, 3}", 4U * x + 6U, sum4_part1(x), sum4_part2(x));
    check("sum of the lanes of vec<u32, 8>{x} + {0, ..., 7}", 8U * x + 28U, sum8_part1(x), sum8_part2(x));
    check("vec<basic_u32<wrapping>, 4>: {x, x + 1, x + 2, max} + {0, 0, 0, 1}", 3U * x + 3U, wrap4_part1(x), wrap4_part2(x));
    check("vec<basic_u32<wrapping>, 8>: {x, ..., x + 6, max} + {0, ..., 0, 1}", 7U * x + 21U, wrap8_part1(x), wrap8_part2(x));
    check("vec<u32, 4> += with max + 1 in the last lane throws std::overflow_error (1 = yes)", 1U,
          static_cast<unsigned>(throws4_part1(x)), static_cast<unsigned>(throws4_part2(x)));
    check("vec<u32, 8> += with max + 1 in the last lane throws std::overflow_error (1 = yes)", 1U,
          static_cast<unsigned>(throws8_part1(x)), static_cast<unsigned>(throws8_part2(x)));

    if (g_bad == 0)
    {
        std::puts("ok");
    }
    return g_bad != 0 ? 1 : 0;
}
#endif
