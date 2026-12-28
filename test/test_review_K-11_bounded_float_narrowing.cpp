// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-11 (S1): bounded_float cross-basis conversion turns a finite value into an infinity
// with no error. Finding L06-F3-04 (rows 4 and 5); reproducer review/verdicts/L06-F3-04/min.cpp.
// Contract bounded_float.adoc:118: a narrowing conversion (f64 to f32) that overflows to infinity
// is an error (std::overflow_error), also when the target is another bounded_float.
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <bit>
#include <cstdint>
#include <stdexcept>
#include <limits>

using namespace boost::safe_numbers;

#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT

int main()
{
    constexpr auto finf {std::numeric_limits<float>::infinity()};
    using pos_f32 = bounded_float<0.0f, finf>;
    using neg_f32 = bounded_float<-finf, 0.0f>;
    using unit_f32 = bounded_float<0.0f, 1.0f>;

    volatile double v_big {1e200};
    volatile double v_exact {0.75};
    const double big {v_big};

    // Control: an exactly representable in-range value converts unchanged
    const bounded_float<0.0, 2.0> src_exact {static_cast<double>(v_exact)};
    const auto exact {static_cast<float>(static_cast<unit_f32>(src_exact))};
    BOOST_TEST_EQ(std::bit_cast<std::uint32_t>(exact), std::bit_cast<std::uint32_t>(0.75f));

    // A finite 1e200 must not become +inf or -inf without an error
    const bounded_float<0.0, 1e300> src_pos {big};
    const bounded_float<-1e300, 1e300> src_neg {-big};
    BOOST_TEST_THROWS(static_cast<void>(static_cast<pos_f32>(src_pos)), std::overflow_error);
    BOOST_TEST_THROWS(static_cast<void>(static_cast<neg_f32>(src_neg)), std::overflow_error);

    // The same value into a target with a finite bound is also reported as the overflow
    using finite_f32 = bounded_float<0.0f, 1.0e30f>;
    BOOST_TEST_THROWS(static_cast<void>(static_cast<finite_f32>(src_pos)), std::overflow_error);

    // The builtin float conversion reports the same error
    BOOST_TEST_THROWS(static_cast<void>(static_cast<float>(src_pos)), std::overflow_error);

    // An infinite source value is not a finite-to-infinite change: it converts as infinity
    constexpr auto dinf {std::numeric_limits<double>::infinity()};
    volatile double v_inf {dinf};
    const bounded_float<0.0, dinf> src_inf {static_cast<double>(v_inf)};
    const auto inf_converted {static_cast<float>(static_cast<pos_f32>(src_inf))};
    BOOST_TEST_EQ(std::bit_cast<std::uint32_t>(inf_converted), std::bit_cast<std::uint32_t>(finf));

    // A finite value that fits the float range converts without error
    const bounded_float<0.0, 1e300> src_fit {static_cast<double>(v_exact)};
    BOOST_TEST_EQ(std::bit_cast<std::uint32_t>(static_cast<float>(static_cast<pos_f32>(src_fit))), std::bit_cast<std::uint32_t>(0.75f));

    // Round to nearest overflows at FLT_MAX plus half an ulp (0x1.ffffffp127): below it the value
    // rounds to FLT_MAX, at it the value rounds to infinity
    volatile double v_max {static_cast<double>(std::numeric_limits<float>::max())};
    volatile double v_below {0x1.fffffefffffffp127};
    volatile double v_edge {0x1.ffffffp127};
    const bounded_float<0.0, 1e300> src_max {static_cast<double>(v_max)};
    const bounded_float<0.0, 1e300> src_below {static_cast<double>(v_below)};
    const bounded_float<0.0, 1e300> src_edge {static_cast<double>(v_edge)};
    BOOST_TEST_EQ(std::bit_cast<std::uint32_t>(static_cast<float>(static_cast<pos_f32>(src_max))),
                  std::bit_cast<std::uint32_t>(std::numeric_limits<float>::max()));
    BOOST_TEST_EQ(std::bit_cast<std::uint32_t>(static_cast<float>(static_cast<pos_f32>(src_below))),
                  std::bit_cast<std::uint32_t>(std::numeric_limits<float>::max()));
    BOOST_TEST_THROWS(static_cast<void>(static_cast<pos_f32>(src_edge)), std::overflow_error);

    // Widening and same-basis conversions between bounded_float types are unchanged
    const bounded_float<0.0f, 2.0f> src_f32 {f32{0.75f}};
    const auto widened {static_cast<bounded_float<0.0, 4.0>>(src_f32)};
    BOOST_TEST_EQ(std::bit_cast<std::uint64_t>(static_cast<double>(widened)), std::bit_cast<std::uint64_t>(0.75));
    const auto same {static_cast<bounded_float<0.0, 4.0>>(src_exact)};
    BOOST_TEST_EQ(std::bit_cast<std::uint64_t>(static_cast<double>(same)), std::bit_cast<std::uint64_t>(0.75));

    return boost::report_errors();
}

#else

// Clang before 18 has no floating point template arguments
int main() {}

#endif // BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT
