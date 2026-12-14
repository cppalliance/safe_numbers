// L07-F1-01: lround, llround, lrint and llrint return an integer that is not the rounded value
// of a finite argument outside the i64 range, with no error (C.CMATH.INT.2).
//
// Every input is an integer-valued float or double, so the correctly rounded value is the input
// itself in any rounding mode. It is computed exactly from
// the bit pattern with cpp_int. A call conforms when it returns that integer or reports an error.

#include <boost/safe_numbers/cmath.hpp>
#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include "oracle/adapt.hpp"
#include "oracle/opaque.hpp"
#include <bit>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <limits>
#include <string>

using namespace boost::safe_numbers;
namespace so = sn::oracle;

// Exact value of a finite, integer-valued double (cpp_int; no floating-point conversion)
static auto exact_integer(const double x) -> so::big
{
    const auto bits {std::bit_cast<std::uint64_t>(x)};
    const auto biased {static_cast<int>((bits >> 52) & 0x7ffU)};
    const auto mant {(bits & ((std::uint64_t {1} << 52) - 1)) | (std::uint64_t {1} << 52)};
    const auto shift {biased - 1075};
    so::big mag {mant};
    if (shift >= 0)
    {
        mag <<= shift;
    }
    else
    {
        if (shift < -52 || (mant & ((std::uint64_t {1} << -shift) - 1)) != 0)
        {
            std::printf("setup error: %a is not an integer\n", x);
            std::exit(2);
        }
        mag >>= -shift;
    }
    return (bits >> 63) != 0 ? so::big {-mag} : mag;
}

// Decimal text of z, shortened for the 309 digit values
static auto text(const so::big& z) -> std::string
{
    const auto s {z.str()};
    return s.size() <= 40 ? s : s.substr(0, 20) + "... (" + std::to_string(s.size() - (z < 0 ? 1 : 0)) + " digits)";
}

static int violations {0};

template <class T, class Fn>
static void check(const char* fn_name, const char* type_name, Fn fn, const typename T::basis_type raw, const bool control)
{
    // float to double is exact, so one decoder serves both types
    const auto as_double {static_cast<double>(raw)};
    const auto expected {exact_integer(as_double)};
    const auto fits {expected >= so::big {std::numeric_limits<std::int64_t>::min()} &&
                     expected <= so::big {std::numeric_limits<std::int64_t>::max()}};

    const T x {sn::opaque(raw)};
    try
    {
        const i64 r {fn(x)};
        const auto got {so::to_z(r)};
        if (got != expected)
        {
            ++violations;
            std::printf("VIOLATION: %s(%s{%a}) returned %s with no error; the rounded value is %s (%s i64)\n",
                        fn_name, type_name, as_double, got.str().c_str(), text(expected).c_str(),
                        fits ? "fits" : "does not fit");
        }
        else if (!control)
        {
            std::printf("unexpected: %s(%s{%a}) is marked out of range but returned the exact value\n",
                        fn_name, type_name, as_double);
        }
    }
    catch (const std::exception& e)
    {
        if (fits)
        {
            // An in-range input must return its value (C.CMATH.INT.1)
            ++violations;
            std::printf("VIOLATION: %s(%s{%a}) threw \"%s\" although the rounded value %s fits i64\n",
                        fn_name, type_name, as_double, e.what(), text(expected).c_str());
        }
        // An out-of-range input that reports an error conforms
    }
}

template <class T>
static void run(const char* type_name, const typename T::basis_type raw, const bool control)
{
    check<T>("lround", type_name, [](const T v) { return lround(v); }, raw, control);
    check<T>("llround", type_name, [](const T v) { return llround(v); }, raw, control);
    check<T>("lrint", type_name, [](const T v) { return lrint(v); }, raw, control);
    check<T>("llrint", type_name, [](const T v) { return llrint(v); }, raw, control);
}

int main()
{
    // Controls: the rounded value fits i64, so it must be returned
    run<f64>("f64", 0x1p53, true);
    run<f64>("f64", 0x1p63 - 1024.0, true);      // largest double below 2^63
    run<f64>("f64", -0x1p63, true);              // INT64_MIN exactly
    run<f32>("f32", 0x1p24F, true);
    run<f32>("f32", 0x1.fffffep62F, true);       // largest float below 2^63
    run<f32>("f32", -0x1p63F, true);

    const auto controls_failed {violations};

    // Finite inputs whose rounded value does not fit i64
    run<f64>("f64", 0x1p63, false);              // INT64_MAX + 1, the first one
    run<f64>("f64", 0x1.0000000000001p63, false);
    run<f64>("f64", 1e30, false);
    run<f64>("f64", std::numeric_limits<double>::max(), false);
    run<f64>("f64", -0x1.0000000000001p63, false); // the first one below INT64_MIN
    run<f64>("f64", -1e30, false);
    run<f64>("f64", std::numeric_limits<double>::lowest(), false);
    run<f32>("f32", 0x1p63F, false);
    run<f32>("f32", 1e30F, false);
    run<f32>("f32", std::numeric_limits<float>::max(), false);
    run<f32>("f32", -0x1.000002p63F, false);
    run<f32>("f32", -1e30F, false);

    std::printf("%d violation(s), %d of them in the in-range controls\n", violations, controls_failed);
    return violations == 0 ? 0 : 1;
}
