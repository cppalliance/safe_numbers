// L08-F3-01: one program, two translation units that select different lane storage for the
// same simd::vec<T, N>.
//
// run.sh builds this file twice, with -DPART=1 and with -DPART=2 (PART 2 has main), and links
// the two objects. The functions of the two parts are ordinary functions with different names.
// In the sum, wrap and throws checks each part uses simd::vec only inside its own functions,
// which take and return builtin values: no vector crosses a translation unit boundary, and the
// only entities the two parts share are the library's own templates. In the two pass checks
// one part calls a function of the other part that takes a simd::vec<u32, N> by value.
//
// Every check runs the same arithmetic in both parts and compares the result with builtin
// arithmetic. The program prints "VIOLATION: ..." and returns 1 when a part returns another
// value, throws where no lane fails, does not throw where a lane fails, or when a check ends in
// a fault (reported from a signal handler). It returns 0 when both parts return the documented
// results.

#include <boost/safe_numbers/simd.hpp>

#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <exception>
#include <stdexcept>
#include <unistd.h>

#ifndef PART
#  error "build with -DPART=1 and -DPART=2 (see run.sh)"
#endif

using namespace boost::safe_numbers;

// The wrapping handler of policies.adoc: the fallback (the wrapped value) becomes the lane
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
#  define OTHER(x) x##_part2
#else
#  define NAME(x) x##_part2
#  define OTHER(x) x##_part1
#endif

// A result, or the fact that the operation threw
struct outcome
{
    unsigned value;
    int threw; // 0: returned, 1: std::overflow_error, 2: another exception
};

const char* NAME(backend)()
{
#ifdef BOOST_SAFE_NUMBERS_HAS_STD_SIMD
    return "std::simd";
#else
    return "array";
#endif
}

// sizeof and alignof of simd::vec<u32, N> as this part sees them
unsigned NAME(layout)(const int n)
{
    return n == 4 ? static_cast<unsigned>(sizeof(simd::vec<u32, 4>) * 100U + alignof(simd::vec<u32, 4>))
                  : static_cast<unsigned>(sizeof(simd::vec<u32, 8>) * 100U + alignof(simd::vec<u32, 8>));
}

// Sum of the lanes of {x, x, ...} + {0, 1, ..., N - 1}: no lane fails
#define DEFINE_SUM(N)                                                                                                  \
outcome NAME(sum##N)(const unsigned x)                                                                                 \
{                                                                                                                      \
    try                                                                                                                \
    {                                                                                                                  \
        const simd::vec<u32, N> a {u32 {x}};                                                                           \
        const simd::vec<u32, N> b {[](const auto i) { return u32 {static_cast<std::uint32_t>(static_cast<int>(i))}; }}; \
        const auto c {a + b};                                                                                          \
        return outcome {static_cast<std::uint32_t>(simd::reduce(c)), 0};                                               \
    }                                                                                                                  \
    catch (const std::overflow_error&)                                                                                 \
    {                                                                                                                  \
        return outcome {0U, 1};                                                                                        \
    }                                                                                                                  \
    catch (...)                                                                                                        \
    {                                                                                                                  \
        return outcome {0U, 2};                                                                                        \
    }                                                                                                                  \
}

// {x, x + 1, ..., max} + {0, ..., 0, 1} on a handler type: the last lane fails, the handler
// returns the wrapped value 0, the other lanes are unchanged. Returns the builtin sum of the lanes.
#define DEFINE_WRAP(N)                                                                                                 \
outcome NAME(wrap##N)(const unsigned x)                                                                                \
{                                                                                                                      \
    try                                                                                                                \
    {                                                                                                                  \
        const simd::vec<w32, N> a {[x](const auto i)                                                                   \
        {                                                                                                              \
            return w32 {static_cast<int>(i) == N - 1 ? 0xFFFFFFFFU : x + static_cast<unsigned>(static_cast<int>(i))};  \
        }};                                                                                                            \
        const simd::vec<w32, N> b {[](const auto i) { return w32 {static_cast<int>(i) == N - 1 ? 1U : 0U}; }};        \
        const auto c {a + b};                                                                                          \
        unsigned sum {};                                                                                               \
        for (int i {}; i < N; ++i)                                                                                     \
        {                                                                                                              \
            sum += static_cast<std::uint32_t>(c[i]);                                                                   \
        }                                                                                                              \
        return outcome {sum, 0};                                                                                       \
    }                                                                                                                  \
    catch (const std::overflow_error&)                                                                                 \
    {                                                                                                                  \
        return outcome {0U, 1};                                                                                        \
    }                                                                                                                  \
    catch (...)                                                                                                        \
    {                                                                                                                  \
        return outcome {0U, 2};                                                                                        \
    }                                                                                                                  \
}

// {x, ..., x, max} += {1, ..., 1}: the last lane fails, so this must throw std::overflow_error
#define DEFINE_THROWS(N)                                                                                               \
outcome NAME(throws##N)(const unsigned x)                                                                              \
{                                                                                                                      \
    try                                                                                                                \
    {                                                                                                                  \
        simd::vec<u32, N> a {[x](const auto i) { return u32 {static_cast<int>(i) == N - 1 ? 0xFFFFFFFFU : x}; }};     \
        const simd::vec<u32, N> b {u32 {1U}};                                                                          \
        a += b;                                                                                                        \
        return outcome {static_cast<std::uint32_t>(a[0]), 0};                                                          \
    }                                                                                                                  \
    catch (const std::overflow_error&)                                                                                 \
    {                                                                                                                  \
        return outcome {0U, 1};                                                                                        \
    }                                                                                                                  \
    catch (...)                                                                                                        \
    {                                                                                                                  \
        return outcome {0U, 2};                                                                                        \
    }                                                                                                                  \
}

// A function of this part that takes a vector by value and sums its lanes, and a caller of
// the same function of the other part
#define DEFINE_CROSS(N)                                                                                                \
unsigned NAME(sum_of##N)(const simd::vec<u32, N> v)                                                                    \
{                                                                                                                      \
    unsigned sum {};                                                                                                   \
    for (int i {}; i < N; ++i)                                                                                         \
    {                                                                                                                  \
        sum += static_cast<std::uint32_t>(v[i]);                                                                       \
    }                                                                                                                  \
    return sum;                                                                                                        \
}                                                                                                                      \
                                                                                                                       \
unsigned OTHER(sum_of##N)(simd::vec<u32, N>);                                                                          \
                                                                                                                       \
outcome NAME(pass##N)(const unsigned x)                                                                                \
{                                                                                                                      \
    const simd::vec<u32, N> v {[x](const auto i) { return u32 {x + static_cast<unsigned>(static_cast<int>(i))}; }};    \
    return outcome {OTHER(sum_of##N)(v), 0};                                                                           \
}

DEFINE_SUM(4)
DEFINE_SUM(8)
DEFINE_WRAP(4)
DEFINE_WRAP(8)
DEFINE_THROWS(4)
DEFINE_THROWS(8)
DEFINE_CROSS(4)
DEFINE_CROSS(8)

#if PART == 2

const char* backend_part1();
unsigned layout_part1(int);
outcome sum4_part1(unsigned);
outcome sum8_part1(unsigned);
outcome wrap4_part1(unsigned);
outcome wrap8_part1(unsigned);
outcome throws4_part1(unsigned);
outcome throws8_part1(unsigned);
outcome pass4_part1(unsigned);
outcome pass8_part1(unsigned);

static int g_bad {};
static const char* volatile g_current {"start"};

// A fault inside a check is reported as a violation of that check
static void on_fault(const int sig)
{
    static const char head[] {"VIOLATION: "};
    static const char tail_segv[] {": the check ended in SIGSEGV\n"};
    static const char tail_other[] {": the check ended in a fatal signal (SIGBUS or SIGILL)\n"};
    const char* const what {g_current};
    static_cast<void>(write(1, head, sizeof(head) - 1U));
    static_cast<void>(write(1, what, std::strlen(what)));
    if (sig == SIGSEGV)
    {
        static_cast<void>(write(1, tail_segv, sizeof(tail_segv) - 1U));
    }
    else
    {
        static_cast<void>(write(1, tail_other, sizeof(tail_other) - 1U));
    }
    _exit(1);
}

static void show(const char* who, const outcome& o)
{
    if (o.threw == 0)
    {
        std::printf("    %s returned %u\n", who, o.value);
    }
    else
    {
        std::printf("    %s threw %s\n", who, o.threw == 1 ? "std::overflow_error" : "another exception");
    }
}

// A check whose documented outcome is the value want with no exception
static void expect_value(const char* what, const unsigned want, const outcome& p1, const outcome& p2)
{
    const bool ok1 {p1.threw == 0 && p1.value == want};
    const bool ok2 {p2.threw == 0 && p2.value == want};
    if (!ok1 || !ok2)
    {
        ++g_bad;
        std::printf("VIOLATION: %s: expected %u from both parts\n", what, want);
        show("part 1", p1);
        show("part 2", p2);
    }
    std::fflush(stdout);
}

// A check whose documented outcome is std::overflow_error
static void expect_throw(const char* what, const outcome& p1, const outcome& p2)
{
    if (p1.threw != 1 || p2.threw != 1)
    {
        ++g_bad;
        std::printf("VIOLATION: %s: expected std::overflow_error from both parts\n", what);
        show("part 1", p1);
        show("part 2", p2);
    }
    std::fflush(stdout);
}

#define CHECK_VALUE(WHAT, WANT, FN)                  \
    do                                               \
    {                                                \
        g_current = WHAT;                            \
        const outcome p1 {FN##_part1(x)};            \
        const outcome p2 {FN##_part2(x)};            \
        expect_value(WHAT, WANT, p1, p2);            \
    } while (false)

#define CHECK_THROW(WHAT, FN)                        \
    do                                               \
    {                                                \
        g_current = WHAT;                            \
        const outcome p1 {FN##_part1(x)};            \
        const outcome p2 {FN##_part2(x)};            \
        expect_throw(WHAT, p1, p2);                  \
    } while (false)

int main()
{
    struct sigaction sa {};
    sa.sa_handler = on_fault;
    sigaction(SIGSEGV, &sa, nullptr);
    sigaction(SIGBUS, &sa, nullptr);
    sigaction(SIGILL, &sa, nullptr);

    volatile unsigned vx {10U};
    const unsigned x {vx};

    std::printf("part 1: backend %s, simd::vec<u32, 4> sizeof %u alignof %u, simd::vec<u32, 8> sizeof %u alignof %u\n",
                backend_part1(), layout_part1(4) / 100U, layout_part1(4) % 100U, layout_part1(8) / 100U, layout_part1(8) % 100U);
    std::printf("part 2: backend %s, simd::vec<u32, 4> sizeof %u alignof %u, simd::vec<u32, 8> sizeof %u alignof %u\n",
                backend_part2(), layout_part2(4) / 100U, layout_part2(4) % 100U, layout_part2(8) / 100U, layout_part2(8) % 100U);
    std::fflush(stdout);

    // No vector crosses from one part to the other in these six checks
    CHECK_VALUE("sum of the lanes of vec<u32, 4>{x} + {0, 1, 2, 3}, x = 10", 4U * x + 6U, sum4);
    CHECK_VALUE("sum of the lanes of vec<u32, 8>{x} + {0, ..., 7}, x = 10", 8U * x + 28U, sum8);
    CHECK_VALUE("sum of the lanes of vec<basic_u32<wrapping>, 4>{x, x + 1, x + 2, max} + {0, 0, 0, 1}, x = 10", 3U * x + 3U, wrap4);
    CHECK_VALUE("sum of the lanes of vec<basic_u32<wrapping>, 8>{x, ..., x + 6, max} + {0, ..., 0, 1}, x = 10", 7U * x + 21U, wrap8);
    CHECK_THROW("vec<u32, 4>{x, x, x, max} += {1, 1, 1, 1}", throws4);
    CHECK_THROW("vec<u32, 8>{x, ..., x, max} += {1, ..., 1}", throws8);

    // The only checks in which a vector crosses: each part passes a vector by value to a function
    // of the other part, which sums the lanes
    CHECK_VALUE("sum of the lanes of a vec<u32, 4>{x, x + 1, x + 2, x + 3} passed by value to the other part, x = 10", 4U * x + 6U, pass4);
    CHECK_VALUE("sum of the lanes of a vec<u32, 8>{x, ..., x + 7} passed by value to the other part, x = 10", 8U * x + 28U, pass8);

    if (g_bad == 0)
    {
        std::puts("ok: both parts return the documented results");
    }

    return g_bad != 0 ? 1 : 0;
}

#endif // PART == 2
