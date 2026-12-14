#include <boost/safe_numbers.hpp>
#include <cstdio>
#include <type_traits>
using namespace boost::safe_numbers;
using BF = bounded_float<0.0f, 1.0f>;
using BD = bounded_float<0.0, 1.0>;
using BU = bounded_uint<0U, 100U>;
using BI = bounded_int<-100, 100>;
#define P(T, A) std::printf("%-6s from %-12s paren-constructible: %d\n", #T, #A, static_cast<int>(std::is_constructible_v<T, A>))
int main()
{
    P(BF, float); P(BF, double); P(BF, long double); P(BF, int); P(BF, bool); P(BF, f32); P(BF, f64);
    P(BD, float); P(BD, double); P(BD, long double); P(BD, int); P(BD, bool); P(BD, f32); P(BD, f64);
    P(BU, bool); P(BU, int); P(BU, double); P(BU, u8); P(BU, u16);
    P(BI, bool); P(BI, int); P(BI, double); P(BI, i8);
    P(f32, double); P(f32, int); P(u8, bool); P(u8, int);
    const double d {1.0000000001};
    try { const BF x(d); std::printf("BF(1.0000000001) = %.9g\n", static_cast<double>(static_cast<float>(x))); } catch (const std::exception& e) { std::printf("BF(1.0000000001) throws %s\n", e.what()); }
    try { const BD y(d); std::printf("BD(1.0000000001) = %.17g\n", static_cast<double>(y)); } catch (const std::exception& e) { std::printf("BD(1.0000000001) throws %s\n", e.what()); }
    return 0;
}
