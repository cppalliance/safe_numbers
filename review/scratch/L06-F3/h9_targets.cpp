// Which targets outside the documented set does a bounded type convert to? (lead for F4, C.CONV.TARGETS.1)
#include <boost/safe_numbers.hpp>
#include <cstdio>
using namespace boost::safe_numbers;
using bu = bounded_uint<0U, 1000U>;
using bi = bounded_int<-1000, 1000>;
using bf = bounded_float<-1.0, 1.0>;
template <class B, class T>
constexpr bool conv {requires(const B b) { static_cast<T>(b); }};
template <class B>
constexpr bool ctx {requires(const B b) { b ? 1 : 0; }};
#define P(B, T) std::printf("  %-12s -> %-12s %d\n", #B, #T, static_cast<int>(conv<B, T>))
int main()
{
    P(bu, bool); P(bu, char); P(bu, char8_t); P(bu, char16_t); P(bu, char32_t); P(bu, wchar_t); P(bu, float); P(bu, double); P(bu, int); P(bu, i32); P(bu, f64);
    P(bi, bool); P(bi, char); P(bi, char8_t); P(bi, wchar_t); P(bi, float); P(bi, double); P(bi, long double); P(bi, unsigned); P(bi, u32); P(bi, f64);
    P(bf, bool); P(bf, int); P(bf, long double); P(bf, f64); P(bf, f32); P(bf, float);
    std::printf("  contextual bool: bu %d bi %d bf %d\n", static_cast<int>(ctx<bu>), static_cast<int>(ctx<bi>), static_cast<int>(ctx<bf>));
    return 0;
}
