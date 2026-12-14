// L07-F2-02 validator: the same comparison with no safe_numbers header at all.
// std::pow(float, float) in constant evaluation versus on runtime operands.
// Exit 1 when the two disagree on finite versus infinite, 0 when they agree.
// Build with -DSN_SKIP_CONSTEXPR where std::pow is not constexpr.

#include <cmath>
#include <cstdio>
#include <limits>

#ifndef SN_SKIP_CONSTEXPR
constexpr float folded {std::pow(0x1.04c354p+0f, 0x1.2ccde2p+12f)};
static_assert(folded == std::numeric_limits<float>::max());
#endif

int main()
{
    volatile float xs[] {0x1.04c354p+0f, 0x1.04d6d8p+0f, 0x1.08c4fep+0f, 0x1.0bc9a2p+0f, 0x1.18a02ap+0f, 0x1.0006eap+0f};
    volatile float ys[] {0x1.2ccde2p+12f, 0x1.281beap+12f, 0x1.4943bep+11f, 0x1.ecb888p+10f, 0x1.e30202p+9f, 0x1.9aa72cp+19f};
    int infinite {};
    for (int i {}; i < 6; ++i)
    {
        const float x {xs[i]};
        const float y {ys[i]};
        const float r {std::pow(x, y)};
        std::printf("runtime std::pow(%a, %a) = %a\n", static_cast<double>(x), static_cast<double>(y), static_cast<double>(r));
        if (i < 5 && std::isinf(r))
        {
            ++infinite;
        }
    }
#ifdef SN_SKIP_CONSTEXPR
    std::printf("constant evaluation not compared; %d of the 5 below-midpoint pairs are +inf at runtime\n", infinite);
    return 0;
#else
    std::printf("constant evaluation of pair 1: %a; %d of the 5 below-midpoint pairs are +inf at runtime\n",
                static_cast<double>(folded), infinite);
    return infinite != 0 ? 1 : 0;
#endif
}
