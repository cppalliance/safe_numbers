// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-12 (S1): lround, llround, lrint and llrint never check that the result fits i64.
// Finding L07-F1-01; reproducer review/verdicts/L07-F1-01/min.cpp.
// Contract C.CMATH.INT.2 (Q-12 (a)): for a finite input whose rounded value is outside the range
// of the result, the call never returns an integer other than the correctly rounded value without
// reporting an error. The error is std::domain_error, as for NaN and infinity (plan 2.3).
// The review/ files are in the git history only; test/Jamfile says how to read them.

#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cfenv>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>

using namespace boost::safe_numbers;

int main()
{
    // Control: in range
    BOOST_TEST_EQ(lround(f64{2.5}), i64{3});

    // 2^63 and -2^64 do not fit i64
    BOOST_TEST_THROWS(static_cast<void>(lround(f64{0x1p63})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(llround(f64{0x1p63})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(lrint(f64{0x1p63})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(llrint(f64{-0x1p64})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(lround(f32{0x1p63f})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(lround(f64{1e30})), std::domain_error);

    // The boundary is exact. 2^63 is out; the largest value below it and -2^63 are in; the next
    // value below -2^63 is out. No float or double lies between, so no rounding reaches 2^63.
    {
        constexpr auto below_max {std::numeric_limits<std::int64_t>::max() - 1023};

        const volatile double top {0x1p63};
        const volatile double top_in {0x1.fffffffffffffp62};
        const volatile double bottom {-0x1p63};
        const volatile double bottom_out {-0x1.0000000000001p63};

        BOOST_TEST_EQ(static_cast<std::int64_t>(static_cast<double>(top_in)), below_max);

        BOOST_TEST_THROWS(static_cast<void>(lround(f64{top})), std::domain_error);
        BOOST_TEST_THROWS(static_cast<void>(llround(f64{top})), std::domain_error);
        BOOST_TEST_THROWS(static_cast<void>(lrint(f64{top})), std::domain_error);
        BOOST_TEST_THROWS(static_cast<void>(llrint(f64{top})), std::domain_error);

        BOOST_TEST_EQ(lround(f64{top_in}), i64{below_max});
        BOOST_TEST_EQ(llround(f64{top_in}), i64{below_max});
        BOOST_TEST_EQ(lrint(f64{top_in}), i64{below_max});
        BOOST_TEST_EQ(llrint(f64{top_in}), i64{below_max});

        // From 2^52 on every double is an integer; below it llround still rounds
        const volatile double last_half {0x1.fffffffffffffp51};
        const volatile double first_odd {0x1.0000000000001p52};
        BOOST_TEST_EQ(lround(f64{last_half}), i64{INT64_C(4503599627370496)});
        BOOST_TEST_EQ(llround(f64{-last_half}), i64{INT64_C(-4503599627370496)});
        BOOST_TEST_EQ(lround(f64{first_odd}), i64{INT64_C(4503599627370497)});
        BOOST_TEST_EQ(llround(f64{-first_odd}), i64{INT64_C(-4503599627370497)});
        BOOST_TEST_EQ(llround(f64{-top_in}), i64{-below_max});

        BOOST_TEST_EQ(lround(f64{bottom}), i64{std::numeric_limits<std::int64_t>::min()});
        BOOST_TEST_EQ(llround(f64{bottom}), i64{std::numeric_limits<std::int64_t>::min()});
        BOOST_TEST_EQ(lrint(f64{bottom}), i64{std::numeric_limits<std::int64_t>::min()});
        BOOST_TEST_EQ(llrint(f64{bottom}), i64{std::numeric_limits<std::int64_t>::min()});

        BOOST_TEST_THROWS(static_cast<void>(lround(f64{bottom_out})), std::domain_error);
        BOOST_TEST_THROWS(static_cast<void>(llround(f64{bottom_out})), std::domain_error);
        BOOST_TEST_THROWS(static_cast<void>(lrint(f64{bottom_out})), std::domain_error);
        BOOST_TEST_THROWS(static_cast<void>(llrint(f64{bottom_out})), std::domain_error);
    }

    // The same boundary for float
    {
        constexpr auto below_max {std::numeric_limits<std::int64_t>::max() - 549755813887};

        const volatile float top {0x1p63f};
        const volatile float top_in {0x1.fffffep62f};
        const volatile float bottom {-0x1p63f};
        const volatile float bottom_out {-0x1.000002p63f};

        BOOST_TEST_THROWS(static_cast<void>(lround(f32{top})), std::domain_error);
        BOOST_TEST_THROWS(static_cast<void>(llround(f32{top})), std::domain_error);
        BOOST_TEST_THROWS(static_cast<void>(lrint(f32{top})), std::domain_error);
        BOOST_TEST_THROWS(static_cast<void>(llrint(f32{top})), std::domain_error);

        BOOST_TEST_EQ(lround(f32{top_in}), i64{below_max});
        BOOST_TEST_EQ(llround(f32{top_in}), i64{below_max});
        BOOST_TEST_EQ(lrint(f32{top_in}), i64{below_max});
        BOOST_TEST_EQ(llrint(f32{top_in}), i64{below_max});

        BOOST_TEST_EQ(lround(f32{bottom}), i64{std::numeric_limits<std::int64_t>::min()});
        BOOST_TEST_EQ(llrint(f32{bottom}), i64{std::numeric_limits<std::int64_t>::min()});

        BOOST_TEST_THROWS(static_cast<void>(lround(f32{bottom_out})), std::domain_error);
        BOOST_TEST_THROWS(static_cast<void>(llrint(f32{bottom_out})), std::domain_error);
    }

    // lrint and llrint follow the rounding mode, and the range test does not depend on it
    {
        const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
        const int saved {std::fegetround()};

        for (const int mode : modes)
        {
            if (std::fesetround(mode) != 0)
            {
                continue; // LCOV_EXCL_LINE
            }

            const volatile double top {0x1p63};
            const volatile double top_in {0x1.fffffffffffffp62};
            const volatile double half {2.5};

            BOOST_TEST_THROWS(static_cast<void>(lrint(f64{top})), std::domain_error);
            BOOST_TEST_THROWS(static_cast<void>(llrint(f64{top})), std::domain_error);
            BOOST_TEST_EQ(lrint(f64{top_in}), i64{std::numeric_limits<std::int64_t>::max() - 1023});
            BOOST_TEST_EQ(llrint(f64{top_in}), i64{std::numeric_limits<std::int64_t>::max() - 1023});
            BOOST_TEST_EQ(lrint(f64{half}), i64{static_cast<std::int64_t>(std::lrint(half))});
        }

        std::fesetround(saved);
    }

    return boost::report_errors();
}
