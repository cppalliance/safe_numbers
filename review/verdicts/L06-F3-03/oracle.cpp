// L06-F3-03 expected values from cpp_int only (validator). No library header.

#include <boost/multiprecision/cpp_int.hpp>
#include <iostream>

using boost::multiprecision::cpp_int;

// Smallest power of two not less than x.
static auto ceil_pow2(const cpp_int& x) -> cpp_int
{
    cpp_int p {1};
    while (p < x)
    {
        p *= 2;
    }
    return p;
}

// Largest power of two not greater than x (x > 0).
static auto floor_pow2(const cpp_int& x) -> cpp_int
{
    cpp_int p {1};
    while (p * 2 <= x)
    {
        p *= 2;
    }
    return p;
}

static void row(const char* fn, const char* x, const char* lo, const char* hi, const char* type_max)
{
    const cpp_int v {x};
    const cpp_int r {std::string {fn} == "ceil" ? ceil_pow2(v) : floor_pow2(v)};
    const bool in_domain {r >= cpp_int {lo} && r <= cpp_int {hi}};
    const bool fits_type {r <= cpp_int {type_max}};
    std::cout << "bit_" << fn << "(" << x << ") in [" << lo << ", " << hi << "] = " << r
              << "  in-domain=" << in_domain << " fits-underlying=" << fits_type << '\n';
}

int main()
{
    row("ceil", "100", "0", "255", "255");
    row("floor", "100", "0", "255", "255");
    row("ceil", "200", "0", "255", "255");
    row("ceil", "150", "0", "200", "255");
    row("ceil", "40000", "0", "65535", "65535");
    row("ceil", "2147483649", "0", "4294967295", "4294967295");
    row("ceil", "9223372036854775809", "0", "18446744073709551615", "18446744073709551615");
    row("ceil", "40", "0", "50", "255");
    row("ceil", "70000", "0", "100000", "4294967295");
    row("floor", "12", "10", "20", "255");
    row("ceil", "200", "1", "255", "255");
    return 0;
}
