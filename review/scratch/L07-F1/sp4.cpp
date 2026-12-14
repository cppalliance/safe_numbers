// Shape bisect 3: which relational operators next to <=> flip unordered to equivalent at gcc -O2?
#include <boost/safe_numbers/floats.hpp>
#include "oracle/opaque.hpp"
#include <compare>
#include <cstdio>
#include <limits>

using namespace boost::safe_numbers;

template <class T>
[[gnu::noinline]] int cmp_bits(const T a, const T b)
{
    int r {0};
#ifdef P_EQ
    r |= (a == b) ? 1 : 0;
#endif
#ifdef P_NE
    r |= (a != b) ? 2 : 0;
#endif
#ifdef P_LT
    r |= (a < b) ? 4 : 0;
#endif
#ifdef P_LE
    r |= (a <= b) ? 8 : 0;
#endif
#ifdef P_GT
    r |= (a > b) ? 16 : 0;
#endif
#ifdef P_GE
    r |= (a >= b) ? 32 : 0;
#endif
    const auto o {a <=> b};
    r |= (o == std::partial_ordering::equivalent) ? 256 : 0;
    r |= (o == std::partial_ordering::unordered) ? 512 : 0;
    return r;
}

int main()
{
    const float nan {std::numeric_limits<float>::quiet_NaN()};
    const int r32 {cmp_bits(f32 {sn::opaque(1.0f)}, f32 {sn::opaque(nan)})};
    const int r64 {cmp_bits(f64 {sn::opaque(1.0)}, f64 {sn::opaque(std::numeric_limits<double>::quiet_NaN())})};
    const int b32 {cmp_bits(sn::opaque(1.0f), sn::opaque(nan))};
    const int b64 {cmp_bits(sn::opaque(1.0), sn::opaque(std::numeric_limits<double>::quiet_NaN()))};
    std::printf("f32 0x%03x  f64 0x%03x  float 0x%03x  double 0x%03x   %s\n", r32, r64, b32, b64,
                ((r32 & r64 & b32 & b64) >> 9) & 1 ? "ok" : "WRONG");
    return 0;
}
