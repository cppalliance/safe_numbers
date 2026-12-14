// H1b: does a user branch before the shift make gcc-ca fail the build for an op that only sometimes fails?
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

#if CASE == 1
[[gnu::noinline]] auto shift(const u32 x, const bounded_uint<0U, 63U> count) -> u32
{
    const auto c {static_cast<u32>(count)};
    if (c >= u32{32U})
    {
        std::puts("large count");
    }
    return x << c;
}
#elif CASE == 2
[[gnu::noinline]] auto shift(const u32 x, const u32 c) -> u32
{
    if (c >= u32{32U})
    {
        std::puts("large count");
    }
    return x << c;
}
#elif CASE == 3
[[gnu::noinline]] auto shift(const u32 x, const u32 c) -> u32
{
    if (c == u32{0U})
    {
        std::puts("zero divisor");
    }
    return x / c;
}
#elif CASE == 4
[[gnu::noinline]] auto shift(const u32 x, const bounded_uint<0U, 1U> flag) -> u32
{
    // domain {0, 1}: after the library's own zero test the divisor is the constant 1
    return x / static_cast<u32>(flag);
}
#elif CASE == 5
[[gnu::noinline]] auto shift(const u32 x, const bounded_uint<0U, 1U> flag) -> u32
{
    const auto d {static_cast<u32>(flag)};
    if (d == u32{0U})
    {
        std::puts("zero divisor");
    }
    return x / d;
}
#elif CASE == 6
[[gnu::noinline]] auto shift(const u32 x, const bounded_uint<31U, 32U> count) -> u32
{
    // domain {31, 32}: one value is fine for x == 1, the other always fails
    return x << static_cast<u32>(count);
}
#elif CASE == 7
[[gnu::noinline]] auto shift(const u32 x, const bounded_uint<0U, 63U> count) -> u32
{
    const auto c {static_cast<u32>(count)};
    u32 r {x};
    switch (static_cast<std::uint32_t>(c) >> 5U)
    {
        case 0U: r = x << c; break;
        default: std::puts("large count"); r = x << c; break;
    }
    return r;
}
#endif

int main()
{
    try
    {
#if CASE == 1 || CASE == 7
        const auto r {shift(u32 {sn::opaque(std::uint32_t{1})}, bounded_uint<0U, 63U> {sn::opaque(static_cast<std::uint8_t>(3))})};
#elif CASE == 2
        const auto r {shift(u32 {sn::opaque(std::uint32_t{1})}, u32 {sn::opaque(std::uint32_t{3})})};
#elif CASE == 3
        const auto r {shift(u32 {sn::opaque(std::uint32_t{8})}, u32 {sn::opaque(std::uint32_t{2})})};
#elif CASE == 4 || CASE == 5
        const auto r {shift(u32 {sn::opaque(std::uint32_t{8})}, bounded_uint<0U, 1U> {sn::opaque(static_cast<std::uint8_t>(1))})};
#elif CASE == 6
        const auto r {shift(u32 {sn::opaque(std::uint32_t{1})}, bounded_uint<31U, 32U> {sn::opaque(static_cast<std::uint8_t>(31))})};
#endif
        std::printf("result %u\n", static_cast<unsigned>(static_cast<std::uint32_t>(r)));
    }
    catch (const std::exception& e)
    {
        std::printf("threw %s\n", e.what());
    }
    return 0;
}
