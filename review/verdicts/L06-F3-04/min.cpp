// L06-F3-04 minimized. A bounded_float with a double basis is converted to a bounded_float with a
// float basis and an infinite bound. A finite source becomes an infinity and nothing is thrown,
// although bounded_float.adoc:118 documents std::overflow_error for that narrowing.
// Exit 1: violation (rows B). Exit 2: a control failed. Rows marked "info" never change the exit code.

#include <boost/safe_numbers/bounded_floats.hpp>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <limits>
#include <stdexcept>

using namespace boost::safe_numbers;

constexpr float finf {std::numeric_limits<float>::infinity()};

enum class outcome
{
    value,
    overflow,
    underflow,
    domain,
    other
};

auto name(const outcome o) -> const char*
{
    switch (o)
    {
        case outcome::value:
            return "returned a value";
        case outcome::overflow:
            return "std::overflow_error";
        case outcome::underflow:
            return "std::underflow_error";
        case outcome::domain:
            return "std::domain_error";
        default:
            return "another exception";
    }
}

// Runs f, stores what it returned in got and reports how it ended.
template <class F>
auto run(F f, float& got) -> outcome
{
    try
    {
        got = f();
        return outcome::value;
    }
    catch (const std::overflow_error&)
    {
        return outcome::overflow;
    }
    catch (const std::underflow_error&)
    {
        return outcome::underflow;
    }
    catch (const std::domain_error&)
    {
        return outcome::domain;
    }
    catch (...)
    {
        return outcome::other;
    }
}

int main()
{
    using pos_f32 = bounded_float<0.0f, finf>;
    using neg_f32 = bounded_float<-finf, 0.0f>;
    using unit_f32 = bounded_float<0.0f, 1.0f>;

    // Runtime inputs: volatile keeps the compiler from folding the conversions.
    volatile double v_big {0x1.4e718d7d7625ap+664};   // 1e200
    volatile double v_above {0x1.0000000000001p+0};   // 1 + 2^-52
    volatile double v_exact {0.75};
    volatile float v_near_max {3.0e38f};
    const double big {v_big};
    const double above {v_above};

    // Facts about the inputs in plain double, with no library involved.
    if (!(std::isfinite(big) && big > static_cast<double>(FLT_MAX) && above > 1.0))
    {
        std::printf("setup problem: the inputs are not what the test assumes\n");
        return 2;
    }

    auto got {0.0f};

    // Control 1: the documented narrowing to the builtin float throws std::overflow_error.
    const bounded_float<0.0, 1e300> src_pos {big};
    const bounded_float<-1e300, 1e300> src_neg {-big};
    auto o {run([&] { return static_cast<float>(src_pos); }, got)};
    std::printf("control: bounded_float<0.0, 1e300>{1e200} -> float: %s\n", name(o));
    if (o != outcome::overflow)
    {
        return 2;
    }

    // Control 2: with a finite target bound the same source is rejected by the target constructor.
    o = run([&] { return static_cast<float>(static_cast<bounded_float<0.0f, 1.0e30f>>(src_pos)); }, got);
    std::printf("control: bounded_float<0.0, 1e300>{1e200} -> bounded_float<0.0f, 1e30f>: %s\n", name(o));
    if (o == outcome::value)
    {
        return 2;
    }

    // Control 3: arithmetic on the infinite-bound target still detects a finite result becoming inf.
    const pos_f32 near_max {static_cast<float>(v_near_max)};
    o = run([&] { return static_cast<float>(near_max + near_max); }, got);
    std::printf("control: bounded_float<0.0f, inf>{3e38f} + itself: %s\n", name(o));
    if (o != outcome::overflow)
    {
        return 2;
    }

    // Control 4: an in-range, exactly representable value converts unchanged.
    const bounded_float<0.0, 2.0> src_exact {static_cast<double>(v_exact)};
    o = run([&] { return static_cast<float>(static_cast<unit_f32>(src_exact)); }, got);
    if (o != outcome::value || got != 0.75f)
    {
        std::printf("setup problem: 0.75 was not preserved\n");
        return 2;
    }

    auto bad {0};

    // Row B1: finite 1e200 into [0, +inf] on a float basis. An exception is due.
    o = run([&] { return static_cast<float>(static_cast<pos_f32>(src_pos)); }, got);
    if (o == outcome::value)
    {
        std::printf("VIOLATION: bounded_float<0.0, 1e300>{1e200} -> bounded_float<0.0f, inf> returned %g, no exception\n",
                    static_cast<double>(got));
        bad = 1;
    }
    else
    {
        std::printf("ok: B1 threw %s\n", name(o));
    }

    // Row B2: finite -1e200 into [-inf, 0] on a float basis. An exception is due.
    o = run([&] { return static_cast<float>(static_cast<neg_f32>(src_neg)); }, got);
    if (o == outcome::value)
    {
        std::printf("VIOLATION: bounded_float<-1e300, 1e300>{-1e200} -> bounded_float<-inf, 0.0f> returned %g, no exception\n",
                    static_cast<double>(got));
        bad = 1;
    }
    else
    {
        std::printf("ok: B2 threw %s\n", name(o));
    }

    // Row A (info only): 1 + 2^-52 is above Max2 = 1 and rounds onto it in float.
    const bounded_float<0.0, 2.0> src_above {above};
    o = run([&] { return static_cast<float>(static_cast<unit_f32>(src_above)); }, got);
    std::printf("info: bounded_float<0.0, 2.0>{1 + 2^-52} -> bounded_float<0.0f, 1.0f>: %s", name(o));
    if (o == outcome::value)
    {
        std::printf(" (%a)", static_cast<double>(got));
    }
    std::printf("\n");

    return bad;
}
