// L09-F1-03 validator minimization. No harness headers.
//
// No SN_PROBE: controls only (must build and return 0 in every config, macro on or off).
// -DSN_PROBE=1: div_ceil(10, 0) on a user handler type, runtime code, constant operands.
// -DSN_PROBE=2: next_multiple_of(10, 0) on the same type.
// -DSN_PROBE=3: constexpr div_ceil(10, 0) on the same type.
// -DSN_PROBE=4: u32{10} / u32{0} on the default type. Sanity probe: with the macro at -O2 this
//               must NOT build, which proves the checks are active in the build under test.
//
// Expected values are literals worked out by hand from policies.adoc:170-189
// (division or modulo by zero hands the dividend to on_error):
//   10 / 0 -> 10, 10 % 0 -> 10, div_ceil(10, 3) -> 4,
//   div_ceil(10, 0) -> d = 10, r = 10, r != 0 so d + 1 = 11,
//   next_multiple_of(10, 0) -> 11 * 0 = 0.

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/integer_utilities.hpp>

#include <cstdint>
#include <cstdio>

namespace sn = boost::safe_numbers;

// The handler of doc/modules/ROOT/pages/policies.adoc:146-155
struct wrapping_handler
{
    template <typename T>
    constexpr auto on_error(const sn::error_kind, const T value, const char*) const noexcept -> T
    {
        return value;
    }
};

using wrap_u32 = sn::basic_u32<wrapping_handler>;

// Same result as wrapping_handler, but counts calls and records the kinds
static int g_calls {0};
static int g_div_zero_calls {0};

struct counting_handler
{
    template <typename T>
    auto on_error(const sn::error_kind kind, const T value, const char*) const noexcept -> T
    {
        ++g_calls;
        if (kind == sn::error_kind::divide_by_zero)
        {
            ++g_div_zero_calls;
        }
        return value;
    }
};

using count_u32 = sn::basic_u32<counting_handler>;

template <typename T>
auto raw(const T v) -> unsigned
{
    return static_cast<unsigned>(static_cast<std::uint32_t>(v));
}

// Opaque zero: the optimizer cannot prove the divisor, so no compile-time check can fire
auto runtime_zero() -> std::uint32_t
{
    volatile std::uint32_t z {0U};
    return z;
}

int main()
{
    auto bad {0};

    const wrap_u32 ten {10U};
    const wrap_u32 zero {0U};
    const wrap_u32 three {3U};

    // Control 1: the operators with a constant zero divisor build on the handler type
    const auto q {ten / zero};
    const auto m {ten % zero};
    const auto c {sn::div_ceil(ten, three)};
    if (raw(q) != 10U || raw(m) != 10U || raw(c) != 4U)
    {
        std::printf("VIOLATION: control: got %u %u %u, expected 10 10 4\n", raw(q), raw(m), raw(c));
        ++bad;
    }

    // Control 2: with a runtime zero the calls return through the handler (no throw, no terminate)
    const count_u32 rt_ten {10U};
    const count_u32 rt_zero {runtime_zero()};
    const auto rd {sn::div_ceil(rt_ten, rt_zero)};
    const auto calls_after_div_ceil {g_calls};
    const auto rn {sn::next_multiple_of(rt_ten, rt_zero)};
    std::printf("runtime zero: div_ceil(10, 0) = %u, next_multiple_of(10, 0) = %u, on_error calls %d then %d, divide_by_zero calls %d\n",
                raw(rd), raw(rn), calls_after_div_ceil, g_calls, g_div_zero_calls);
    if (raw(rd) != 11U || raw(rn) != 0U || calls_after_div_ceil != 2 || g_calls != 4 || g_div_zero_calls != 4)
    {
        std::printf("VIOLATION: control: runtime zero divisor on the handler type did not give 11, 0 with 2 + 2 divide_by_zero calls\n");
        ++bad;
    }

#if defined(SN_PROBE) && SN_PROBE == 1
    const auto d {sn::div_ceil(ten, zero)};
    std::printf("probe 1: div_ceil(10, 0) builds, = %u\n", raw(d));
    if (raw(d) != 11U)
    {
        ++bad;
    }
#elif defined(SN_PROBE) && SN_PROBE == 2
    const auto n {sn::next_multiple_of(ten, zero)};
    std::printf("probe 2: next_multiple_of(10, 0) builds, = %u\n", raw(n));
    if (raw(n) != 0U)
    {
        ++bad;
    }
#elif defined(SN_PROBE) && SN_PROBE == 3
    constexpr auto cq {wrap_u32 {10U} / wrap_u32 {0U}};
    constexpr auto cd {sn::div_ceil(wrap_u32 {10U}, wrap_u32 {0U})};
    std::printf("probe 3: constexpr 10 / 0 = %u, constexpr div_ceil(10, 0) = %u\n", raw(cq), raw(cd));
    if (raw(cq) != 10U || raw(cd) != 11U)
    {
        ++bad;
    }
#elif defined(SN_PROBE) && SN_PROBE == 4
    const auto u {sn::u32 {10U} / sn::u32 {0U}};
    std::printf("probe 4: u32{10} / u32{0} builds, = %u\n", raw(u));
#endif

    return bad == 0 ? 0 : 1;
}
