// L05-F2-01: with BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT, an operation on runtime operands is a
// build error when a comparison of the operand with the failing value dominates it.
//
// Every operand below is a runtime value (read through sn::opaque, passed through noinline
// functions and a std::vector). Each case tests the documented runtime error of one operation in
// table-driven form: "if the operand is the failing value, expect the exception".
// SN_CASE selects one case (1 to 6); without it all cases are compiled.
// The program returns 0 when every expected exception was seen, 1 otherwise.

#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cstdint>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <vector>

using namespace boost::safe_numbers;

namespace
{

int g_seen {0};
int g_expected {0};

#if !defined(SN_CASE) || SN_CASE == 1
// i32 division: a zero divisor must throw std::domain_error
[[gnu::noinline]] void case_signed_div(const std::vector<std::int32_t>& divisors, const i32 num)
{
    for (const auto raw : divisors)
    {
        const i32 den {raw};
        if (den == i32 {0})
        {
            try
            {
                static_cast<void>(num / den);
            }
            catch (const std::domain_error&)
            {
                ++g_seen;
            }
        }
        else
        {
            static_cast<void>(num / den);
        }
    }
}
#endif

#if !defined(SN_CASE) || SN_CASE == 2
// u32 modulo: a zero divisor must throw std::domain_error
[[gnu::noinline]] void case_unsigned_mod(const std::vector<std::uint32_t>& divisors, const u32 num)
{
    for (const auto raw : divisors)
    {
        const u32 den {raw};
        if (den == u32 {0U})
        {
            try
            {
                static_cast<void>(num % den);
            }
            catch (const std::domain_error&)
            {
                ++g_seen;
            }
        }
        else
        {
            static_cast<void>(num % den);
        }
    }
}
#endif

#if !defined(SN_CASE) || SN_CASE == 3
// u32 subtraction: 0 - 1 must throw std::underflow_error
[[gnu::noinline]] void case_unsigned_sub(const std::vector<std::uint32_t>& values)
{
    for (const auto raw : values)
    {
        const u32 x {raw};
        if (x == u32 {0U})
        {
            try
            {
                static_cast<void>(x - u32 {1U});
            }
            catch (const std::underflow_error&)
            {
                ++g_seen;
            }
        }
        else
        {
            static_cast<void>(x - u32 {1U});
        }
    }
}
#endif

#if !defined(SN_CASE) || SN_CASE == 4
// i32 division: MIN / -1 must throw std::overflow_error
[[gnu::noinline]] void case_signed_min_div(const i32 a, const i32 b)
{
    if (a == i32 {std::numeric_limits<std::int32_t>::min()} && b == i32 {-1})
    {
        try
        {
            static_cast<void>(a / b);
        }
        catch (const std::overflow_error&)
        {
            ++g_seen;
        }
    }
}
#endif

#if !defined(SN_CASE) || SN_CASE == 5
// u32 left shift: a count equal to the width must throw std::overflow_error
[[gnu::noinline]] void case_unsigned_shl(const std::vector<std::uint32_t>& counts)
{
    for (const auto raw : counts)
    {
        const u32 count {raw};
        if (count == u32 {32U})
        {
            try
            {
                static_cast<void>(u32 {1U} << count);
            }
            catch (const std::overflow_error&)
            {
                ++g_seen;
            }
        }
    }
}
#endif

#if !defined(SN_CASE) || SN_CASE == 6
// i32 modulo after a loop that ends when the value reaches zero: must throw std::domain_error
[[gnu::noinline]] void case_signed_mod_after_loop(const i32 start, const i32 num)
{
    auto d {start};
    while (d != i32 {0})
    {
        d = d / i32 {2};
    }
    try
    {
        static_cast<void>(num % d);
    }
    catch (const std::domain_error&)
    {
        ++g_seen;
    }
}
#endif

} // namespace

int main()
{
#if !defined(SN_CASE) || SN_CASE == 1
    case_signed_div({sn::opaque(std::int32_t {3}), sn::opaque(std::int32_t {0}), sn::opaque(std::int32_t {-7})},
                    i32 {sn::opaque(std::int32_t {100})});
    ++g_expected;
#endif
#if !defined(SN_CASE) || SN_CASE == 2
    case_unsigned_mod({sn::opaque(std::uint32_t {3}), sn::opaque(std::uint32_t {0})}, u32 {sn::opaque(std::uint32_t {100})});
    ++g_expected;
#endif
#if !defined(SN_CASE) || SN_CASE == 3
    case_unsigned_sub({sn::opaque(std::uint32_t {5}), sn::opaque(std::uint32_t {0})});
    ++g_expected;
#endif
#if !defined(SN_CASE) || SN_CASE == 4
    case_signed_min_div(i32 {sn::opaque(std::numeric_limits<std::int32_t>::min())}, i32 {sn::opaque(std::int32_t {-1})});
    case_signed_min_div(i32 {sn::opaque(std::int32_t {12})}, i32 {sn::opaque(std::int32_t {-1})});
    ++g_expected;
#endif
#if !defined(SN_CASE) || SN_CASE == 5
    case_unsigned_shl({sn::opaque(std::uint32_t {4}), sn::opaque(std::uint32_t {32})});
    ++g_expected;
#endif
#if !defined(SN_CASE) || SN_CASE == 6
    case_signed_mod_after_loop(i32 {sn::opaque(std::int32_t {40})}, i32 {sn::opaque(std::int32_t {7})});
    ++g_expected;
#endif

    if (g_seen != g_expected)
    {
        std::printf("VIOLATION: %d of %d documented runtime exceptions were seen\n", g_seen, g_expected);
        return 1;
    }
    std::printf("ok: %d of %d documented runtime exceptions were seen\n", g_seen, g_expected);
    return 0;
}
