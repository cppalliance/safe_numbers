// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-30 follow-up: with exceptions disabled, no violation at run time may return a value.
// Clang 14 with -std=c++2b and libstdc++ 12 takes the constant-evaluated branch at run time, and that
// branch then returned the wrapped result. Every violation ends in boost::throw_exception or in std::abort.

#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <csetjmp>
#include <csignal>
#include <cstdint>
#include <exception>
#include <limits>

using namespace boost::safe_numbers;

namespace {

std::jmp_buf stopped;

extern "C" void on_abort(int)
{
    std::longjmp(stopped, 1);
}

} // namespace

namespace boost {

BOOST_NORETURN void throw_exception(const std::exception&)
{
    std::longjmp(stopped, 1);
}

BOOST_NORETURN void throw_exception(const std::exception&, const boost::source_location&)
{
    std::longjmp(stopped, 1);
}

} // namespace boost

namespace {

template <typename Operation>
bool stops(const Operation operation)
{
    if (setjmp(stopped) == 0)
    {
        operation();
        return false;
    }

    return true;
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

    BOOST_TEST(!stops([] { sink = T{one_value} + T{one_value}; }));

    BOOST_TEST(stops([] { sink = T{highest_value} + T{one_value}; }));
    BOOST_TEST(stops([] { sink = T{lowest_value} - T{one_value}; }));
    BOOST_TEST(stops([] { sink = T{highest_value} * T{highest_value}; }));
    BOOST_TEST(stops([] { sink = T{one_value} / T{zero_value}; }));
    BOOST_TEST(stops([] { sink = T{one_value} % T{zero_value}; }));
}

} // namespace

int main()
{
    std::signal(SIGABRT, on_abort);

    test_type<u8>();
    test_type<u16>();
    test_type<u32>();
    test_type<u64>();
    test_type<i8>();
    test_type<i16>();
    test_type<i32>();
    test_type<i64>();

    return boost::report_errors();
}
