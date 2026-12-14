// L09-F1-03: with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT, div_ceil and next_multiple_of on a
// user handler type with a constant zero divisor do not build, although handler types are exempt
// from the compile-time checks and the handler defines the result.
//
// Without SN_CALL this TU is the control: 10 / 0, 10 % 0 and div_ceil(10, 3) on the handler type,
// constant operands in runtime code. -DSN_CALL=1 adds div_ceil(10, 0), -DSN_CALL=2 adds
// next_multiple_of(10, 0), -DSN_CALL=3 adds a constexpr variable initialized with div_ceil(10, 0)
// next to one initialized with 10 / 0. run.sh builds each variant with the macro defined.

#include <boost/safe_numbers.hpp>

#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;

namespace
{

// The handler of doc/modules/ROOT/pages/policies.adoc:146-155
struct wrapping_handler
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T
    {
        return value;
    }
};

using wrap_u32 = basic_u32<wrapping_handler>;

auto raw(const wrap_u32 v) -> unsigned
{
    return static_cast<unsigned>(static_cast<std::uint32_t>(v));
}

} // namespace

int main()
{
    auto bad {0};
    const wrap_u32 ten {10U};
    const wrap_u32 zero {0U};
    const wrap_u32 three {3U};

    // Control: the operators with a constant zero divisor build and return the dividend
    const auto q {ten / zero};
    const auto m {ten % zero};
    const auto c {div_ceil(ten, three)};
    if (raw(q) != 10U || raw(m) != 10U || raw(c) != 4U)
    {
        std::printf("VIOLATION: control: 10 / 0, 10 %% 0, div_ceil(10, 3) on the handler type gave %u, %u, %u\n", raw(q), raw(m), raw(c));
        ++bad;
    }

#if defined(SN_CALL) && SN_CALL == 1
    const auto d {div_ceil(ten, zero)};
    std::printf("div_ceil(10, 0) on the handler type builds and returns %u\n", raw(d));
#elif defined(SN_CALL) && SN_CALL == 2
    const auto n {next_multiple_of(ten, zero)};
    std::printf("next_multiple_of(10, 0) on the handler type builds and returns %u\n", raw(n));
#elif defined(SN_CALL) && SN_CALL == 3
    constexpr auto cq {wrap_u32 {10U} / wrap_u32 {0U}};
    constexpr auto cd {div_ceil(wrap_u32 {10U}, wrap_u32 {0U})};
    std::printf("constexpr 10 / 0 and constexpr div_ceil(10, 0) on the handler type build and are %u and %u\n", raw(cq), raw(cd));
#endif

    return bad == 0 ? 0 : 1;
}
