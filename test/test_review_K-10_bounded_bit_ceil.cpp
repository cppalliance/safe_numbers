// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-10 (S1): bit_ceil and bit_floor on bounded_uint inherit the wrap to 0 of
// boost::core::bit_ceil and throw inside noexcept. Finding L06-F3-03; reproducer
// review/verdicts/L06-F3-03/min.cpp.
// Contract C.BIT.CEIL.1 (b), (c) (Q-12): for a bounded_uint, a result outside [Min, Max] or not
// representable in the underlying type is reported to the caller; it is never returned and the
// call never ends in std::terminate. A power of two that does not fit the underlying type is
// std::overflow_error; a result outside [Min, Max] is std::domain_error (plan 2.3). Today the
// first two checks fail and the last two terminate the process.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cstdint>
#include <stdexcept>

using namespace boost::safe_numbers;

int main()
{
    // Control: 128 fits the domain
    BOOST_TEST_EQ(static_cast<unsigned>(static_cast<std::uint8_t>(bit_ceil(bounded_uint<0U, 255U>{std::uint8_t{100U}}))), 128U);

    // 256 does not fit std::uint8_t; 0 must not come back
    BOOST_TEST_THROWS(static_cast<void>(bit_ceil(bounded_uint<0U, 200U>{std::uint8_t{150U}})), std::overflow_error);
    BOOST_TEST_THROWS(static_cast<void>(bit_ceil(bounded_uint<0U, 255U>{std::uint8_t{200U}})), std::overflow_error);

    // 64 > 50 and 8 < 10: reported to the caller, not std::terminate
    BOOST_TEST_THROWS(static_cast<void>(bit_ceil(bounded_uint<0U, 50U>{std::uint8_t{40U}})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(bit_floor(bounded_uint<10U, 20U>{std::uint8_t{12U}})), std::domain_error);

    // The boundary: 128 is the largest power of two of std::uint8_t, 129 has no ceiling
    BOOST_TEST_EQ(static_cast<unsigned>(static_cast<std::uint8_t>(bit_ceil(bounded_uint<0U, 255U>{std::uint8_t{128U}}))), 128U);
    BOOST_TEST_THROWS(static_cast<void>(bit_ceil(bounded_uint<0U, 255U>{std::uint8_t{129U}})), std::overflow_error);

    // A wider underlying type
    BOOST_TEST_EQ(static_cast<unsigned>(static_cast<std::uint16_t>(bit_ceil(bounded_uint<0U, 60000U>{std::uint16_t{20000U}}))), 32768U);
    BOOST_TEST_THROWS(static_cast<void>(bit_ceil(bounded_uint<0U, 60000U>{std::uint16_t{40000U}})), std::overflow_error);
    BOOST_TEST_THROWS(static_cast<void>(bit_ceil(bounded_uint<0U, 20000U>{std::uint16_t{16385U}})), std::domain_error);

    // bit_floor never overflows; in range it is returned
    BOOST_TEST_EQ(static_cast<unsigned>(static_cast<std::uint8_t>(bit_floor(bounded_uint<0U, 255U>{std::uint8_t{255U}}))), 128U);
    BOOST_TEST_EQ(static_cast<unsigned>(static_cast<std::uint8_t>(bit_floor(bounded_uint<0U, 255U>{std::uint8_t{0U}}))), 0U);

    // Only the bounded forms can throw, so only they lose noexcept
    static_assert(noexcept(bit_ceil(u8{std::uint8_t{3U}})));
    static_assert(noexcept(bit_floor(u8{std::uint8_t{3U}})));
    static_assert(noexcept(bit_ceil(u128{})));
    // The operand is built beforehand: its constructor is not noexcept either
    const bounded_uint<0U, 255U> bounded {std::uint8_t{3U}};
    static_assert(!noexcept(bit_ceil(bounded)));
    static_assert(!noexcept(bit_floor(bounded)));

    return boost::report_errors();
}
