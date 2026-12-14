// Contraction witness: with a = 1 + 2^-27 and c = -(1 + 2^-26), a * a + c is 0 when the multiply
// is rounded first and 2^-54 when it is fused. Exit 0 when not fused, 1 when fused.

#include "oracle/opaque.hpp"
#include <cstdio>

[[gnu::noinline]] static double mul_add(const double a, const double c)
{
    return a * a + c;
}

int main()
{
    const auto r {mul_add(sn::opaque(1.0 + 0x1p-27), sn::opaque(-(1.0 + 0x1p-26)))};
    std::printf("%a\n", r);
    return r == 0.0 ? 0 : 1;
}
