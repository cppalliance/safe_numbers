// H1: gcc-ca build error for runtime operands whose bounded domain makes a basis op always fail
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

#ifndef CASE
#define CASE 1
#endif

int main()
{
    int rc {0};
#if CASE == 1
    using b_t = bounded_uint<200U, 255U>;
    const b_t a {sn::opaque(static_cast<std::uint8_t>(210))};
    const b_t b {sn::opaque(static_cast<std::uint8_t>(220))};
    try
    {
        const auto r {static_cast<u8>(a) * static_cast<u8>(b)};
        std::printf("no throw: %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r)));
        rc = 1;
    }
    catch (const std::overflow_error& e)
    {
        std::printf("threw overflow_error: %s\n", e.what());
    }
#elif CASE == 2
    using b_t = bounded_uint<0U, 10U>;
    using c_t = bounded_uint<20U, 30U>;
    const b_t a {sn::opaque(static_cast<std::uint8_t>(5))};
    const c_t b {sn::opaque(static_cast<std::uint8_t>(25))};
    try
    {
        const auto r {static_cast<u8>(a) - static_cast<u8>(b)};
        std::printf("no throw: %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r)));
        rc = 1;
    }
    catch (const std::underflow_error& e)
    {
        std::printf("threw underflow_error: %s\n", e.what());
    }
#elif CASE == 3
    using b_t = bounded_uint<40U, 50U>;
    const b_t c {sn::opaque(static_cast<std::uint8_t>(45))};
    const u32 x {sn::opaque(std::uint32_t{1})};
    try
    {
        const auto r {x << static_cast<u32>(c)};
        std::printf("no throw: %u\n", static_cast<unsigned>(static_cast<std::uint32_t>(r)));
        rc = 1;
    }
    catch (const std::overflow_error& e)
    {
        std::printf("threw overflow_error: %s\n", e.what());
    }
#elif CASE == 4
    using b_t = bounded_int<100, 127>;
    const b_t a {sn::opaque(static_cast<std::int8_t>(110))};
    const b_t b {sn::opaque(static_cast<std::int8_t>(120))};
    try
    {
        const auto r {static_cast<i8>(a) + static_cast<i8>(b)};
        std::printf("no throw: %d\n", static_cast<int>(static_cast<std::int8_t>(r)));
        rc = 1;
    }
    catch (const std::overflow_error& e)
    {
        std::printf("threw overflow_error: %s\n", e.what());
    }
#elif CASE == 5
    using b_t = bounded_uint<200U, 255U>;
    const b_t a {sn::opaque(static_cast<std::uint8_t>(210))};
    const b_t b {sn::opaque(static_cast<std::uint8_t>(220))};
    try
    {
        const auto r {static_cast<u8>(a) + static_cast<u8>(b)};
        std::printf("no throw: %u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r)));
        rc = 1;
    }
    catch (const std::overflow_error& e)
    {
        std::printf("threw overflow_error: %s\n", e.what());
    }
#elif CASE == 6
    using b_t = bounded_uint<70000U, 80000U>;
    const b_t a {sn::opaque(std::uint32_t{70001})};
    const b_t b {sn::opaque(std::uint32_t{79999})};
    try
    {
        const auto r {static_cast<u32>(a) * static_cast<u32>(b)};
        std::printf("no throw: %u\n", static_cast<unsigned>(static_cast<std::uint32_t>(r)));
        rc = 1;
    }
    catch (const std::overflow_error& e)
    {
        std::printf("threw overflow_error: %s\n", e.what());
    }
#elif CASE == 7
    using b_t = bounded_int<-128, -100>;
    const b_t a {sn::opaque(static_cast<std::int8_t>(-110))};
    const b_t b {sn::opaque(static_cast<std::int8_t>(-120))};
    try
    {
        const auto r {static_cast<i8>(a) * static_cast<i8>(b)};
        std::printf("no throw: %d\n", static_cast<int>(static_cast<std::int8_t>(r)));
        rc = 1;
    }
    catch (const std::overflow_error& e)
    {
        std::printf("threw overflow_error: %s\n", e.what());
    }
#endif
    return rc;
}
