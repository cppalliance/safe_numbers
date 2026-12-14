// Float literals and numeric_limits spot checks.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/literals.hpp>
#include <boost/safe_numbers/limits.hpp>
#include "oracle/adapt.hpp"
#include "oracle/constexpr_probe.hpp"
#include <cfloat>
#include <cstdio>
#include <cstring>
#include <limits>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
namespace so = sn::oracle;

template <class F>
unsigned long long bits(F f)
{
    unsigned long long u {0};
    std::memcpy(&u, &f, sizeof(F));
    return u;
}

#define FROW32(TOK) \
    do { \
        std::printf("%-48s", #TOK "_f32"); \
        try { const float lib {static_cast<float>(TOK##_f32)}; const float bare {TOK##f}; \
              std::printf(" lib=%a bare=%a via-long-double=%a %s\n", lib, bare, static_cast<float>(TOK##L), bits(lib) == bits(bare) ? "same" : "DIFFERS from bare float literal"); } \
        catch (const std::exception& e) { std::printf(" throws %s (bare=%a)\n", e.what(), TOK##f); } \
    } while (false)

#define FROW64(TOK) \
    do { \
        std::printf("%-48s", #TOK "_f64"); \
        try { const double lib {static_cast<double>(TOK##_f64)}; const double bare {TOK}; \
              std::printf(" lib=%a bare=%a %s\n", lib, bare, bits(lib) == bits(bare) ? "same" : "DIFFERS from bare double literal"); } \
        catch (const std::exception& e) { std::printf(" throws %s (bare=%a)\n", e.what(), static_cast<double>(TOK)); } \
    } while (false)

int main()
{
    std::printf("sizeof(long double)=%zu LDBL_MANT_DIG=%d\n", sizeof(long double), LDBL_MANT_DIG);
    FROW32(3.14);
    FROW32(0.1);
    FROW32(1.00000005960464477539062500001);      // just above the midpoint of 1.0f and its successor
    FROW32(1.0000000596046448);
    FROW32(16777217.0);
    FROW32(3.4028234e38);
    FROW32(3.40282347e38);                         // FLT_MAX to 9 significant digits
    FROW32(3.4028235e38);                          // shortest round-trip form of FLT_MAX
    FROW32(3.4028235677973366e38);                 // midpoint of FLT_MAX and 2^128
    FROW32(1e-46);
    FROW32(1e-50);
    FROW32(0x1.fffffep127);
    FROW32(0.0);
    FROW64(2.718281828459045);
    FROW64(1.7976931348623157e308);
    FROW64(1.7976931348623158e308);
    FROW64(1.00000000000000011102230246251565404236316680908203125001);
    FROW64(4.9e-324);
    FROW64(1e-400);
    return 0;
}
