// L06-F3-02 premise check, no library: is static_cast<long long>(FLT_MAX) undefined behavior?
// FLT_MAX is (2^24 - 1) * 2^104, about 3.4e38. LLONG_MAX is 2^63 - 1, about 9.2e18.
// The truncated value is not representable in long long, so [conv.fpint] makes the conversion
// undefined, and a constant expression must reject it.
// -DPREMISE_CONTROL swaps in the largest float below 2^63, which must be accepted.

#include <limits>

#ifdef PREMISE_CONTROL
constexpr auto src {9223371487098961920.0F}; // 2^63 - 2^39, exactly representable in float
#else
constexpr auto src {std::numeric_limits<float>::max()};
#endif

constexpr auto x {static_cast<long long>(src)};

int main()
{
    return x != 0 ? 0 : 1;
}
