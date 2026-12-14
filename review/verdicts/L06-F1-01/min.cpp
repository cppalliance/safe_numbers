// L06-F1-01 minimized: safe integer types as bounds (C.BOUNDED.BOUNDTYPES.1, part b).
// Expected per contract: every MIN_CASE compiles and main returns 0.
// MIN_CASE 0: builtin bounds (control).
// MIN_CASE 1: u8 bounds, the declaration of doc/modules/ROOT/pages/random.adoc:113.
// MIN_CASE 2: i8 bounds, doc/modules/ROOT/pages/bounded_int.adoc:14.

#include <boost/safe_numbers/bounded_integers.hpp>
#include <cstdint>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

#ifndef MIN_CASE
#define MIN_CASE 1
#endif

#if MIN_CASE == 0
using percent = bounded_uint<std::uint8_t{0}, std::uint8_t{100}>;
using celsius = bounded_int<std::int8_t{-40}, std::int8_t{85}>;
#elif MIN_CASE == 1
using percent = bounded_uint<u8{0}, u8{100}>;
using celsius = bounded_int<std::int8_t{-40}, std::int8_t{85}>;
#elif MIN_CASE == 2
using percent = bounded_uint<std::uint8_t{0}, std::uint8_t{100}>;
using celsius = bounded_int<i8{-40}, i8{85}>;
#endif

// Returns true when constructing T from value throws std::domain_error
template <typename T, typename U>
auto throws_domain_error(const U value) -> bool
{
    try
    {
        const T x {value};
        static_cast<void>(x);
    }
    catch (const std::domain_error&)
    {
        return true;
    }

    return false;
}

int main()
{
    auto failures {0};

    if (static_cast<unsigned>(static_cast<std::uint8_t>(percent{std::uint8_t{0}})) != 0U ||
        static_cast<unsigned>(static_cast<std::uint8_t>(percent{std::uint8_t{100}})) != 100U ||
        !throws_domain_error<percent>(std::uint8_t{101}))
    {
        std::printf("VIOLATION: percent does not have the domain [0, 100]\n");
        ++failures;
    }

    if (static_cast<int>(static_cast<std::int8_t>(celsius{std::int8_t{-40}})) != -40 ||
        static_cast<int>(static_cast<std::int8_t>(celsius{std::int8_t{85}})) != 85 ||
        !throws_domain_error<celsius>(std::int8_t{-41}) ||
        !throws_domain_error<celsius>(std::int8_t{86}))
    {
        std::printf("VIOLATION: celsius does not have the domain [-40, 85]\n");
        ++failures;
    }

    return failures == 0 ? 0 : 1;
}
