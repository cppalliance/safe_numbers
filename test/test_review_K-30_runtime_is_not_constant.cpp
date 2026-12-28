// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-30 follow-up: an operation at run time must not take the constant-evaluated branch.
// std::is_constant_evaluated returns true at run time with Clang 14, -std=c++2b and libstdc++ 12.
// Only the run-time branch throws by way of boost::throw_exception, which adds the location.

#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <boost/throw_exception.hpp>
#include <cstdint>
#include <exception>
#include <limits>

using namespace boost::safe_numbers;

namespace {

template <typename Operation>
void test_location(const Operation operation)
{
    try
    {
        operation();
        BOOST_ERROR("No exception");
    }
    catch (const std::exception& e)
    {
        BOOST_TEST_NE(boost::get_throw_location(e).line(), 0U);
    }
}

template <typename T>
void test_type()
{
    using basis = typename T::basis_type;

    static volatile basis lowest_value {std::numeric_limits<basis>::min()};
    static volatile basis highest_value {std::numeric_limits<basis>::max()};
    static volatile basis zero_value {0};
    static volatile basis one_value {1};
    static T sink {};

    test_location([] { sink = T{highest_value} + T{one_value}; });
    test_location([] { sink = T{lowest_value} - T{one_value}; });
    test_location([] { sink = T{highest_value} * T{highest_value}; });
    test_location([] { sink = T{one_value} / T{zero_value}; });
    test_location([] { sink = T{one_value} % T{zero_value}; });
}

void test_bounded()
{
    using bounded = bounded_uint<0U, 100U>;

    static volatile std::uint8_t high_value {200U};

    test_location([] { [[maybe_unused]] const auto value {bounded{std::uint8_t{high_value}}}; });
}

} // namespace

int main()
{
    test_type<u8>();
    test_type<u16>();
    test_type<u32>();
    test_type<u64>();
    test_type<i8>();
    test_type<i16>();
    test_type<i32>();
    test_type<i64>();
    test_bounded();

    return boost::report_errors();
}
