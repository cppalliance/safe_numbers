// L09-F1-02: div_ceil with a zero divisor on a handler type does not return what on_error returned.
//
// A handler type defines the result of a failed operation as the value on_error returns
// (doc/modules/ROOT/pages/policies.adoc:167). div_ceil(a, 0) calls on_error for a / 0 and again
// for a % 0, then adds 1 to the first returned value when the second one is not zero. With a
// returned value of MAX that addition fails too and on_error is called a third time with
// error_kind::overflow.

#include <boost/safe_numbers.hpp>

#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"

#include <cstdint>
#include <cstdio>

using namespace boost::safe_numbers;

namespace
{

// Returns a fixed value for every failed operation
struct sentinel_handler
{
    template <class T>
    constexpr auto on_error(error_kind, T, const char*) const noexcept -> T
    {
        return T {42};
    }
};

using rec_u8 = basic_u8<sn::recording_handler>; // on_error records the call and returns the fallback
using rec_u32 = basic_u32<sn::recording_handler>;
using sen_u32 = basic_u32<sentinel_handler>;

auto r8(const unsigned v) -> rec_u8
{
    return rec_u8 {sn::opaque(static_cast<std::uint8_t>(v))};
}

auto r32(const std::uint32_t v) -> rec_u32
{
    return rec_u32 {sn::opaque(v)};
}

auto s32(const std::uint32_t v) -> sen_u32
{
    return sen_u32 {sn::opaque(v)};
}

auto kind_name(const error_kind k) -> const char*
{
    return k == error_kind::divide_by_zero ? "divide_by_zero" : (k == error_kind::overflow ? "overflow" : "other");
}

} // namespace

int main()
{
    auto bad {0};

    // Control 1: the division operator. One call (divide_by_zero, fallback 10); its value is the result.
    sn::reset_record(true);
    const auto q {r32(10U) / r32(0U)};
    if (sn::record().calls != 1 || sn::record().last.kind != error_kind::divide_by_zero || sn::last_fallback<std::uint32_t>() != 10U ||
        q != r32(10U))
    {
        std::printf("VIOLATION: control: 10 / 0 on the handler type did not report (divide_by_zero, 10) once and return 10\n");
        ++bad;
    }

    // Control 2: div_ceil with a nonzero divisor. No call, exact result.
    sn::reset_record(true);
    const auto c {div_ceil(r32(10U), r32(3U))};
    if (sn::record().calls != 0 || c != r32(4U))
    {
        std::printf("VIOLATION: control: div_ceil(10, 3) on the handler type is not 4 with no call\n");
        ++bad;
    }

    // 1. div_ceil(10, 0), handler returns its fallback (10) for every call
    sn::reset_record(true);
    const auto d1 {div_ceil(r32(10U), r32(0U))};
    std::printf("div_ceil(10, 0), fallback-returning handler: %d on_error calls, result %u\n", sn::record().calls,
                static_cast<unsigned>(static_cast<std::uint32_t>(d1)));
    if (d1 != r32(10U))
    {
        std::printf("VIOLATION: div_ceil(10, 0) on a handler type returned %u; on_error returned 10 in each of its %d calls\n",
                    static_cast<unsigned>(static_cast<std::uint32_t>(d1)), sn::record().calls);
        ++bad;
    }

    // 2. div_ceil(10, 0), handler returns 42 for every failed operation
    const auto d2 {div_ceil(s32(10U), s32(0U))};
    std::printf("div_ceil(10, 0), handler returning 42: result %u\n", static_cast<unsigned>(static_cast<std::uint32_t>(d2)));
    if (d2 != s32(42U))
    {
        std::printf("VIOLATION: div_ceil(10, 0) on a handler type whose on_error always returns 42 returned %u\n",
                    static_cast<unsigned>(static_cast<std::uint32_t>(d2)));
        ++bad;
    }

    // 3. div_ceil(255, 0) on 8 bits: the only failure of the call is the zero divisor
    sn::reset_record(true);
    const auto d3 {div_ceil(r8(255U), r8(0U))};
    std::printf("div_ceil(u8 255, 0), fallback-returning handler: %d on_error calls, result %u, kinds:", sn::record().calls,
                static_cast<unsigned>(static_cast<std::uint8_t>(d3)));
    auto overflow_calls {0};
    for (const auto& call : sn::record().log)
    {
        std::printf(" %s (\"%s\")", kind_name(call.kind), call.msg);
        overflow_calls += call.kind == error_kind::overflow ? 1 : 0;
    }
    std::printf("\n");
    if (overflow_calls != 0)
    {
        std::printf("VIOLATION: div_ceil(u8 255, 0) on a handler type reported error_kind::overflow (an addition) to on_error; "
                    "the result is %u\n",
                    static_cast<unsigned>(static_cast<std::uint8_t>(d3)));
        ++bad;
    }

    // 4. next_multiple_of(10, 0): the same two calls; the result is (returned value + 1) * 0
    sn::reset_record(true);
    const auto d4 {next_multiple_of(r32(10U), r32(0U))};
    std::printf("next_multiple_of(10, 0), fallback-returning handler: %d on_error calls, result %u\n", sn::record().calls,
                static_cast<unsigned>(static_cast<std::uint32_t>(d4)));
    if (d4 != r32(10U))
    {
        std::printf("VIOLATION: next_multiple_of(10, 0) on a handler type returned %u; on_error returned 10 in each of its %d calls\n",
                    static_cast<unsigned>(static_cast<std::uint32_t>(d4)), sn::record().calls);
        ++bad;
    }

    return bad == 0 ? 0 : 1;
}
