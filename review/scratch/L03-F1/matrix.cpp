// Which static_cast<B>(S) compile? requires-probe matrix (conversion operators are constrained
// templates, so the probe is SFINAE-friendly).
#include <boost/safe_numbers.hpp>
#include <cstdio>
#include <cstdint>

using namespace boost::safe_numbers;

template <class S, class B>
constexpr bool conv {requires (S s) { static_cast<B>(s); }};

template <class S>
void row(const char* name)
{
    std::printf("%-22s", name);
#define C(B) std::printf(" %s", conv<S, B> ? #B : ".");
    C(bool) C(char) C(signed char) C(unsigned char) C(char8_t) C(char16_t) C(char32_t) C(wchar_t)
    C(short) C(unsigned short) C(int) C(unsigned) C(long) C(unsigned long) C(long long) C(unsigned long long)
    C(__int128) C(unsigned __int128) C(float) C(double) C(long double)
    C(boost::int128::int128) C(boost::int128::uint128)
    C(u8) C(u32) C(u128) C(i8) C(i32) C(i128) C(f32) C(f64) C(sat_u8) C(sat_i32)
#undef C
    std::printf("\n");
}

int main()
{
    row<u8>("u8"); row<u32>("u32"); row<u64>("u64"); row<u128>("u128");
    row<i8>("i8"); row<i32>("i32"); row<i64>("i64"); row<i128>("i128");
    row<f32>("f32"); row<f64>("f64"); row<sat_f32>("sat_f32");
    row<bounded_uint<0U, 100U>>("bounded_uint<0,100>");
    row<bounded_uint<0U, 100000U>>("bounded_uint<0,1e5>");
    row<bounded_int<-100, 100>>("bounded_int<-100,100>");
    row<bounded_int<-100000, 100000>>("bounded_int<-1e5,1e5>");
    row<bounded_float<0.0f, 1.0f>>("bounded_float<f>");
    row<bounded_float<0.0, 1.0>>("bounded_float<d>");
    return 0;
}
