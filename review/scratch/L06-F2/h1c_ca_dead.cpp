// H1c: an operation that is never executed at runtime, but whose block the compiler cannot prove dead
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/integer_utilities.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>

using namespace boost::safe_numbers;

#if CASE == 1
[[gnu::noinline]] auto scale(const u32 x, const bounded_uint<40U, 50U> count, const bool do_shift) -> u32
{
    return do_shift ? x << static_cast<u32>(count) : x;
}
#elif CASE == 2
[[gnu::noinline]] auto side_or_area(const bounded_uint<70000U, 80000U> side, const bool want_area) -> u32
{
    const auto s {static_cast<u32>(side)};
    return want_area ? s * s : s;
}
#elif CASE == 3
[[gnu::noinline]] auto power(const bounded_uint<70000U, 80000U> base, const u32 exp) -> u32
{
    return ipow(static_cast<u32>(base), exp);
}
#endif

int main()
{
#if CASE == 1
    const auto r {scale(u32 {sn::opaque(std::uint32_t{7})}, bounded_uint<40U, 50U> {sn::opaque(static_cast<std::uint8_t>(45))}, sn::opaque(false))};
#elif CASE == 2
    const auto r {side_or_area(bounded_uint<70000U, 80000U> {sn::opaque(std::uint32_t{70001})}, sn::opaque(false))};
#elif CASE == 3
    const auto r {power(bounded_uint<70000U, 80000U> {sn::opaque(std::uint32_t{70001})}, u32 {sn::opaque(std::uint32_t{1})})};
#endif
    std::printf("result %u\n", static_cast<unsigned>(static_cast<std::uint32_t>(r)));
    return 0;
}
