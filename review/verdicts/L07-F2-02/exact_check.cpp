// L07-F2-02 validator: independent placement of x^y against the float rounding midpoints.
// Uses cpp_int only for the decision: x = X * 2^ex and y = M / 2^k exactly, so
//   x^y < mid  <=>  X^M < 2^(-ex * M) * mid^(2^k)
// X^M is enclosed by directed-rounding square-and-multiply on 400-bit cpp_int mantissas,
// and the right side is exact. No safe_numbers header and no harness header is used.

#include <boost/multiprecision/cpp_int.hpp>
#include <boost/multiprecision/cpp_bin_float.hpp>
#include <cmath>
#include <cstdio>
#include <cstdlib>

using boost::multiprecision::cpp_int;
using big_float = boost::multiprecision::cpp_bin_float_100;

static constexpr int precision_bits {400};

// value = m * 2^e
struct scaled
{
    cpp_int m {};
    long long e {};
};

static auto mul_dir(const scaled& a, const scaled& b, const bool up) -> scaled
{
    scaled r {a.m * b.m, a.e + b.e};
    const auto top {static_cast<long long>(msb(r.m)) + 1};
    if (top > precision_bits)
    {
        const auto shift {static_cast<unsigned>(top - precision_bits)};
        if (up)
        {
            r.m += (cpp_int {1} << shift) - 1;
        }
        r.m >>= shift;
        r.e += shift;
    }
    return r;
}

static auto pow_dir(const cpp_int& base, const unsigned long long n, const bool up) -> scaled
{
    scaled result {cpp_int {1}, 0};
    scaled b {base, 0};
    auto rem {n};
    while (rem != 0)
    {
        if ((rem & 1U) != 0)
        {
            result = mul_dir(result, b, up);
        }
        rem >>= 1U;
        if (rem != 0)
        {
            b = mul_dir(b, b, up);
        }
    }
    return result;
}

// Sign of (a.m * 2^a.e) - (r.m * 2^r.e), and the relative difference as a double
static auto compare(const scaled& a, const scaled& r, double& rel) -> int
{
    cpp_int lhs {a.m};
    cpp_int rhs {r.m};
    if (a.e >= r.e)
    {
        lhs <<= static_cast<unsigned>(a.e - r.e);
    }
    else
    {
        rhs <<= static_cast<unsigned>(r.e - a.e);
    }
    const cpp_int diff {lhs - rhs};
    rel = static_cast<double>(big_float {diff} / big_float {rhs});
    return diff.sign();
}

// Splits a positive float into odd integer mantissa and binary exponent
static auto split(const float v, long long& mant, int& exp2) -> void
{
    int e {};
    const double f {std::frexp(static_cast<double>(v), &e)};
    auto m {static_cast<long long>(std::ldexp(f, 24))};
    e -= 24;
    while ((m & 1) == 0)
    {
        m >>= 1;
        ++e;
    }
    mant = m;
    exp2 = e;
}

static auto check(const float x, const float y) -> void
{
    long long xm {};
    long long ym {};
    int xe {};
    int ye {};
    split(x, xm, xe);
    split(y, ym, ye);
    if (ye > 0)
    {
        ym <<= ye;
        ye = 0;
    }
    const unsigned k {static_cast<unsigned>(-ye)};          // y = ym / 2^k
    const auto m {static_cast<unsigned long long>(ym)};

    const scaled lo {pow_dir(cpp_int {xm}, m, false)};
    const scaled hi {pow_dir(cpp_int {xm}, m, true)};

    // Upper midpoint 2^128 - 2^103 = 2^103 * (2^25 - 1); lower midpoint 2^103 * (2^25 - 3)
    const auto shift {static_cast<long long>(-xe) * static_cast<long long>(m)
                      + 103LL * static_cast<long long>(1ULL << k)};
    const scaled upper {pow(cpp_int {(1 << 25) - 1}, static_cast<unsigned>(1U << k)), shift};
    const scaled lower {pow(cpp_int {(1 << 25) - 3}, static_cast<unsigned>(1U << k)), shift};

    double rel_lo {};
    double rel_hi {};
    double rel_dummy {};
    const int below_upper {compare(hi, upper, rel_hi)};     // < 0: the enclosure top is under the midpoint
    const int above_upper {compare(lo, upper, rel_lo)};     // > 0: the enclosure bottom is over the midpoint
    const int above_lower {compare(lo, lower, rel_dummy)};  // > 0: over FLT_MAX minus half an ulp

    // (x^y / mid)^(2^k) = 1 + rel, so x^y - mid = mid * rel / 2^k, and one ulp is 2^104
    const double scale {(static_cast<double>((1 << 25) - 1) / 2.0) / static_cast<double>(1ULL << k)};
    const char* verdict {"UNDECIDED"};
    if (below_upper < 0 && above_lower > 0)
    {
        verdict = "exact result is below the midpoint: correctly rounded value is FLT_MAX (finite)";
    }
    else if (above_upper > 0)
    {
        verdict = "exact result is above the midpoint: correctly rounded value is +inf";
    }

    // Second opinion: cpp_bin_float_100 pow, a different algorithm from the interval power above
    const big_float bf {pow(big_float {x}, big_float {y})};
    const big_float mid {ldexp(big_float {(1 << 25) - 1}, 103)};
    const auto bf_ulp {static_cast<double>((bf - mid) / ldexp(big_float {1}, 104))};

    std::printf("x=%a y=%a  y=%llu/2^%u\n  enclosure margin in ulp: [%.6e, %.6e]\n  cpp_bin_float_100 margin in ulp: %.6e\n  %s\n",
                static_cast<double>(x), static_cast<double>(y), m, k, rel_lo * scale, rel_hi * scale, bf_ulp, verdict);
    std::printf("  host powf at runtime: %a\n", static_cast<double>(powf(x, y)));
}

int main()
{
    volatile float xs[] {0x1.04c354p+0f, 0x1.04c354p+0f, 0x1.04d6d8p+0f, 0x1.08c4fep+0f, 0x1.0bc9a2p+0f,
                         0x1.18a02ap+0f, 0x1.0006eap+0f};
    volatile float ys[] {0x1.2ccde0p+12f, 0x1.2ccde2p+12f, 0x1.281beap+12f, 0x1.4943bep+11f, 0x1.ecb888p+10f,
                         0x1.e30202p+9f, 0x1.9aa72cp+19f};
    for (int i {}; i < 7; ++i)
    {
        check(xs[i], ys[i]);
    }
    return 0;
}
