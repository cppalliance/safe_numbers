// L07-F1-01 minimized (validator): lround, llround, lrint and llrint on a finite f64 or f32
// whose rounded value lies outside [INT64_MIN, INT64_MAX] (C.CMATH.INT.2).
//
// No i64 can hold such a value, so the only conforming outcome is a reported error.
// A normal return is a violation whatever integer comes back.
// Public library headers and the standard library only. Exit 1 on violation, 0 otherwise.

#include <boost/safe_numbers/cmath.hpp>
#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <exception>

using namespace boost::safe_numbers;

static int violations {0};
static int control_failures {0};

// The rounded value of x does not fit i64: fn(x) must not return normally
template <class T, class Fn>
static void must_report(const char* what, Fn fn, const T x)
{
    try
    {
        const i64 r {fn(x)};
        ++violations;
        std::printf("VIOLATION: %s returned %" PRId64 " with no error\n", what, static_cast<std::int64_t>(r));
    }
    catch (const std::exception&)
    {
        // conforming: the error was reported
    }
}

// The rounded value of x is exactly `expected`: fn(x) must return it
template <class T, class Fn>
static void must_equal(const char* what, Fn fn, const T x, const std::int64_t expected)
{
    try
    {
        const i64 r {fn(x)};
        if (static_cast<std::int64_t>(r) != expected)
        {
            ++control_failures;
            std::printf("CONTROL FAILED: %s returned %" PRId64 ", expected %" PRId64 "\n",
                        what, static_cast<std::int64_t>(r), expected);
        }
    }
    catch (const std::exception& e)
    {
        ++control_failures;
        std::printf("CONTROL FAILED: %s threw \"%s\", expected %" PRId64 "\n", what, e.what(), expected);
    }
}

int main()
{
    // volatile: the arguments are read at runtime, nothing is folded
    volatile double d_2p63 {0x1p63};                    // 9223372036854775808 == INT64_MAX + 1
    volatile double d_below_min {-0x1.0000000000001p63}; // -9223372036854777856 == INT64_MIN - 2048
    volatile double d_1e30 {1e30};
    volatile double d_neg_1e30 {-1e30};
    volatile float f_2p63 {0x1p63F};                    // 9223372036854775808
    volatile float f_neg_1e30 {-1e30F};

    volatile double d_2p53 {0x1p53};                    // 9007199254740992
    volatile double d_top {0x1.fffffffffffffp62};       // 9223372036854774784, largest double below 2^63
    volatile double d_min {-0x1p63};                    // INT64_MIN exactly
    volatile float f_top {0x1.fffffep62F};              // 9223371487098961920, largest float below 2^63

    const auto lr {[](const auto v) { return lround(v); }};
    const auto llr {[](const auto v) { return llround(v); }};
    const auto lri {[](const auto v) { return lrint(v); }};
    const auto llri {[](const auto v) { return llrint(v); }};

    // In-range controls with literal expected values
    must_equal("lround(f64{0x1p53})", lr, f64 {d_2p53}, INT64_C(9007199254740992));
    must_equal("llrint(f64{0x1p53})", llri, f64 {d_2p53}, INT64_C(9007199254740992));
    must_equal("lround(f64{0x1.fffffffffffffp62})", lr, f64 {d_top}, INT64_C(9223372036854774784));
    must_equal("llround(f64{0x1.fffffffffffffp62})", llr, f64 {d_top}, INT64_C(9223372036854774784));
    must_equal("lrint(f64{-0x1p63})", lri, f64 {d_min}, INT64_MIN);
    must_equal("llround(f64{-0x1p63})", llr, f64 {d_min}, INT64_MIN);
    must_equal("lround(f32{0x1.fffffep62})", lr, f32 {f_top}, INT64_C(9223371487098961920));
    must_equal("llrint(f32{0x1.fffffep62})", llri, f32 {f_top}, INT64_C(9223371487098961920));

    // Finite, rounded value outside i64
    must_report("lround(f64{0x1p63})", lr, f64 {d_2p63});
    must_report("llround(f64{0x1p63})", llr, f64 {d_2p63});
    must_report("lrint(f64{0x1p63})", lri, f64 {d_2p63});
    must_report("llrint(f64{0x1p63})", llri, f64 {d_2p63});
    must_report("lround(f64{-0x1.0000000000001p63})", lr, f64 {d_below_min});
    must_report("llrint(f64{-0x1.0000000000001p63})", llri, f64 {d_below_min});
    must_report("lround(f64{1e30})", lr, f64 {d_1e30});
    must_report("llrint(f64{1e30})", llri, f64 {d_1e30});
    must_report("llround(f64{-1e30})", llr, f64 {d_neg_1e30});
    must_report("lrint(f64{-1e30})", lri, f64 {d_neg_1e30});
    must_report("lround(f32{0x1p63})", lr, f32 {f_2p63});
    must_report("llround(f32{0x1p63})", llr, f32 {f_2p63});
    must_report("lrint(f32{-1e30})", lri, f32 {f_neg_1e30});
    must_report("llrint(f32{-1e30})", llri, f32 {f_neg_1e30});

    std::printf("%d violation(s), %d control failure(s)\n", violations, control_failures);
    return (violations != 0 || control_failures != 0) ? 1 : 0;
}
