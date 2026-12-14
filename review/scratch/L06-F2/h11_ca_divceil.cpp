// H11: gcc-ca and div_ceil / next_multiple_of on bounded operands
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/integer_utilities.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>

using namespace boost::safe_numbers;

int main()
{
    using b_t = bounded_uint<0U, 100U>;
#if CASE == 1   // constant zero divisor on a bounded type: C.CA.DIAG.1 (e) expects a build error
    const auto r {div_ceil(b_t {7U}, b_t {0U})};
    std::printf("%u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r)));
#elif CASE == 2 // valid constant call must build
    const auto r {div_ceil(b_t {7U}, b_t {2U})};
    std::printf("%u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r)));
#elif CASE == 3 // runtime operands must build
    const auto r {div_ceil(b_t {sn::opaque(static_cast<std::uint8_t>(7))}, b_t {sn::opaque(static_cast<std::uint8_t>(2))})};
    std::printf("%u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r)));
#elif CASE == 4 // constant bounded arithmetic error in runtime code: bounded types are not in C.CA.DIAG.1, must build
    try
    {
        const auto r {b_t {60U} + b_t {50U}};
        std::printf("%u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r)));
    }
    catch (const std::domain_error& e)
    {
        std::printf("threw %s\n", e.what());
    }
#elif CASE == 5 // constant bounded division by zero in runtime code
    try
    {
        const auto r {b_t {60U} / b_t {0U}};
        std::printf("%u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r)));
    }
    catch (const std::domain_error& e)
    {
        std::printf("threw %s\n", e.what());
    }
#elif CASE == 6 // constant out-of-domain construction in runtime code
    try
    {
        const b_t r {static_cast<std::uint8_t>(150)};
        std::printf("%u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r)));
    }
    catch (const std::domain_error& e)
    {
        std::printf("threw %s\n", e.what());
    }
#elif CASE == 7 // constant narrowing conversion that fails, runtime code
    try
    {
        const bounded_uint<0U, 1000U> v {static_cast<std::uint16_t>(500)};
        const auto r {static_cast<u8>(v)};
        std::printf("%u\n", static_cast<unsigned>(static_cast<std::uint8_t>(r)));
    }
    catch (const std::domain_error& e)
    {
        std::printf("threw %s\n", e.what());
    }
#endif
    return 0;
}
