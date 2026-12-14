// L06-F3-04: converting a double-based bounded_float to a float-based bounded_float narrows the
// value to float first and validates the narrowed value (bounded_floats.hpp:131-138). A source
// value outside the target bounds is accepted when rounding moves it onto a bound, and a finite
// value becomes an infinity without any error when the target has an infinite bound
// (C.BOUNDED.CONV.2; bounded_float.adoc:118).

#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>
#include <limits>
#include <stdexcept>

using namespace boost::safe_numbers;

constexpr float finf {std::numeric_limits<float>::infinity()};

// The source value lies outside the target's bounds, or cannot be represented as a finite float:
// an exception is due. Returning a value is the violation.
template <class To, class From>
auto expect_error(const char* what, const From from, const double source) -> int
{
    try
    {
        const auto to {static_cast<To>(from)};
        const auto got {static_cast<double>(static_cast<float>(to))};
        std::printf("VIOLATION: %s: source %.17g (%a) must be rejected, but the conversion returned %.17g (%a)\n", what, source,
                    source, got, got);
        return 1;
    }
    catch (const std::exception& e)
    {
        std::printf("ok: %s threw: %s\n", what, e.what());
        return 0;
    }
}

int main()
{
    auto bad {0};

    // Controls.
    {
        // Same basis: 1.0000000000000002 is above Max2 = 1.0 and is rejected.
        const bounded_float<0.0, 2.0> a {sn::opaque(1.0000000000000002)};
        try
        {
            static_cast<void>(static_cast<bounded_float<0.0, 1.0>>(a));
            std::printf("setup problem: the same-basis control did not throw\n");
            return 2;
        }
        catch (const std::domain_error&)
        {
        }

        // To the builtin float: a finite value that becomes an infinity throws std::overflow_error.
        const bounded_float<0.0, 1e300> b {sn::opaque(1e200)};
        try
        {
            static_cast<void>(static_cast<float>(b));
            std::printf("setup problem: the builtin float control did not throw\n");
            return 2;
        }
        catch (const std::overflow_error&)
        {
        }

        // In range and exactly representable: preserved.
        const bounded_float<0.0, 2.0> c {sn::opaque(0.75)};
        if (static_cast<float>(static_cast<bounded_float<0.0f, 1.0f>>(c)) != 0.75f)
        {
            std::printf("setup problem: 0.75 was not preserved\n");
            return 2;
        }
    }

    // 1. A source value above Max2 that rounds down onto Max2.
    bad |= expect_error<bounded_float<0.0f, 1.0f>>("bounded_float<0.0, 2.0>{1.0000000000000002} -> bounded_float<0.0f, 1.0f>",
                                                   bounded_float<0.0, 2.0> {sn::opaque(1.0000000000000002)}, 1.0000000000000002);
    bad |= expect_error<bounded_float<0.0f, 1.0f>>("bounded_float<0.0, 2.0>{1.00000001} -> bounded_float<0.0f, 1.0f>",
                                                   bounded_float<0.0, 2.0> {sn::opaque(1.00000001)}, 1.00000001);

    // 2. A source value below Min2 that rounds up onto Min2.
    bad |= expect_error<bounded_float<0.5f, 1.0f>>("bounded_float<-2.0, 2.0>{0.49999999999} -> bounded_float<0.5f, 1.0f>",
                                                   bounded_float<-2.0, 2.0> {sn::opaque(0.49999999999)}, 0.49999999999);

    // 3. A finite source value that becomes an infinity in float; the target has an infinite bound.
    bad |= expect_error<bounded_float<0.0f, finf>>("bounded_float<0.0, 1e300>{1e200} -> bounded_float<0.0f, +inf>",
                                                   bounded_float<0.0, 1e300> {sn::opaque(1e200)}, 1e200);
    bad |= expect_error<bounded_float<-finf, 0.0f>>("bounded_float<-1e300, 1e300>{-1e200} -> bounded_float<-inf, 0.0f>",
                                                    bounded_float<-1e300, 1e300> {sn::opaque(-1e200)}, -1e200);

    return bad;
}
