// L09-F1-02 minimized, no harness headers.
// div_ceil(a, 0) and next_multiple_of(a, 0) on a handler type whose on_error returns a value.
// Exit 1 when the result is not a value on_error returned, or on_error saw a kind other than
// divide_by_zero (the claim's reading). Exit 2 when a control or the observation itself differs.
// The "composed" lines show the same expression written with the type's own operators.

#include <boost/safe_numbers.hpp>

#include <cstdint>
#include <cstdio>
#include <type_traits>

using namespace boost::safe_numbers;

namespace
{

struct call_entry
{
    error_kind kind {};
    unsigned long long value {};
    const char* msg {nullptr};
};

call_entry g_calls[8] {};
auto g_count {0};

// Returns the fallback unchanged (policies.adoc wrapping_handler) and logs the call
struct wrap_log_handler
{
    template <class T>
    constexpr auto on_error(const error_kind k, const T value, const char* msg) const noexcept -> T
    {
        if (!std::is_constant_evaluated())
        {
            if (g_count < 8)
            {
                g_calls[g_count] = call_entry {k, static_cast<unsigned long long>(value), msg};
            }
            ++g_count;
        }
        return value;
    }
};

// Returns 42 for every failed operation
struct fixed_handler
{
    template <class T>
    constexpr auto on_error(const error_kind, const T, const char*) const noexcept -> T
    {
        return T {42};
    }
};

using w8 = basic_u8<wrap_log_handler>;
using w32 = basic_u32<wrap_log_handler>;
using f32h = basic_u32<fixed_handler>;

volatile std::uint32_t v_zero {0U};
volatile std::uint32_t v_ten {10U};
volatile std::uint8_t v_zero8 {0U};
volatile std::uint8_t v_max8 {255U};

auto kind_name(const error_kind k) -> const char*
{
    switch (k)
    {
        case error_kind::overflow:
            return "overflow";
        case error_kind::underflow:
            return "underflow";
        case error_kind::divide_by_zero:
            return "divide_by_zero";
        default:
            return "other";
    }
}

void print_calls()
{
    for (auto i {0}; i < g_count && i < 8; ++i)
    {
        std::printf("    on_error #%d: kind=%s value=%llu msg=\"%s\"\n", i + 1, kind_name(g_calls[i].kind), g_calls[i].value,
                    g_calls[i].msg);
    }
}

} // namespace

#ifndef BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT
// Constant evaluation gives the same values as runtime
static_assert(static_cast<std::uint32_t>(div_ceil(f32h {10U}, f32h {0U})) == 43U);
static_assert(static_cast<std::uint32_t>(div_ceil(w32 {10U}, w32 {0U})) == 11U);
static_assert(static_cast<std::uint8_t>(div_ceil(w8 {std::uint8_t {255}}, w8 {std::uint8_t {0}})) == 0U);
static_assert(static_cast<std::uint32_t>(next_multiple_of(w32 {10U}, w32 {0U})) == 0U);
#endif

int main()
{
    auto claim_bad {0};
    auto unexpected {0};

    const w32 ten {static_cast<std::uint32_t>(v_ten)};
    const w32 zero {static_cast<std::uint32_t>(v_zero)};

    // Control: the operator. One call (divide_by_zero, 10), result 10.
    g_count = 0;
    const auto q {static_cast<std::uint32_t>(ten / zero)};
    std::printf("10 / 0: calls=%d result=%u\n", g_count, static_cast<unsigned>(q));
    print_calls();
    if (g_count != 1 || g_calls[0].kind != error_kind::divide_by_zero || g_calls[0].value != 10ULL || q != 10U)
    {
        ++unexpected;
    }

    // Control: nonzero divisor. No call, 4.
    g_count = 0;
    const auto c {static_cast<std::uint32_t>(div_ceil(ten, w32 {3U}))};
    std::printf("div_ceil(10, 3): calls=%d result=%u\n", g_count, static_cast<unsigned>(c));
    if (g_count != 0 || c != 4U)
    {
        ++unexpected;
    }

    // 1. div_ceil(10, 0), on_error returns 10 each time. Claim expects 10; observed 11 after 2 calls.
    g_count = 0;
    const auto d1 {static_cast<std::uint32_t>(div_ceil(ten, zero))};
    std::printf("div_ceil(10, 0): calls=%d result=%u\n", g_count, static_cast<unsigned>(d1));
    print_calls();
    if (d1 != 10U)
    {
        std::printf("VIOLATION (claim reading): div_ceil(10, 0) returned %u, on_error returned 10\n", static_cast<unsigned>(d1));
        ++claim_bad;
    }
    if (d1 != 11U || g_count != 2)
    {
        ++unexpected;
    }

    // The same expression written with the operators of the type (integer_utilities.adoc:304-306)
    g_count = 0;
    const auto d {ten / zero};
    const auto r {ten % zero};
    const auto composed {static_cast<std::uint32_t>(r != w32 {0U} ? d + w32 {1U} : d)};
    std::printf("composed a / b + (a %% b != 0): calls=%d result=%u\n", g_count, static_cast<unsigned>(composed));
    if (composed != d1)
    {
        ++unexpected;
    }

    // 2. on_error returns 42 for every call. Claim expects 42; observed 43.
    const f32h ften {static_cast<std::uint32_t>(v_ten)};
    const f32h fzero {static_cast<std::uint32_t>(v_zero)};
    const auto d2 {static_cast<std::uint32_t>(div_ceil(ften, fzero))};
    std::printf("div_ceil(10, 0), on_error returns 42: result=%u\n", static_cast<unsigned>(d2));
    if (d2 != 42U)
    {
        std::printf("VIOLATION (claim reading): div_ceil(10, 0) returned %u, on_error returned 42\n", static_cast<unsigned>(d2));
        ++claim_bad;
    }
    if (d2 != 43U)
    {
        ++unexpected;
    }

    // 3. u8: div_ceil(255, 0). Claim expects no overflow call; observed a third call (overflow, 0).
    const w8 max8 {static_cast<std::uint8_t>(v_max8)};
    const w8 zero8 {static_cast<std::uint8_t>(v_zero8)};
    g_count = 0;
    const auto d3 {static_cast<std::uint8_t>(div_ceil(max8, zero8))};
    std::printf("div_ceil(u8 255, 0): calls=%d result=%u\n", g_count, static_cast<unsigned>(d3));
    print_calls();
    auto overflow_calls {0};
    for (auto i {0}; i < g_count && i < 8; ++i)
    {
        overflow_calls += g_calls[i].kind == error_kind::overflow ? 1 : 0;
    }
    if (overflow_calls != 0)
    {
        std::printf("VIOLATION (claim reading): div_ceil(u8 255, 0) reported error_kind::overflow %d time(s)\n", overflow_calls);
        ++claim_bad;
    }
    if (g_count != 3 || overflow_calls != 1 || d3 != 0U)
    {
        ++unexpected;
    }

    // 4. next_multiple_of(10, 0). Claim expects 10; observed 0 after 2 calls.
    g_count = 0;
    const auto d4 {static_cast<std::uint32_t>(next_multiple_of(ten, zero))};
    std::printf("next_multiple_of(10, 0): calls=%d result=%u\n", g_count, static_cast<unsigned>(d4));
    if (d4 != 10U)
    {
        std::printf("VIOLATION (claim reading): next_multiple_of(10, 0) returned %u, on_error returned 10\n",
                    static_cast<unsigned>(d4));
        ++claim_bad;
    }
    if (d4 != 0U || g_count != 2)
    {
        ++unexpected;
    }

    if (unexpected != 0)
    {
        std::printf("UNEXPECTED: %d observation(s) differ from the values recorded in the verdict\n", unexpected);
        return 2;
    }

    return claim_bad == 0 ? 0 : 1;
}
