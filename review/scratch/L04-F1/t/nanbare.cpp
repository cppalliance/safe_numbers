// Bare double: sNaN + 1.0 folded by the compiler against the hardware result
#include <bit>
#include <cstdint>
#include <cstdio>
#include <limits>
#include "oracle/opaque.hpp"

constexpr double snan_v {std::numeric_limits<double>::signaling_NaN()};
#if defined(__clang__)
// Clang does not fold an operation that yields a NaN
constexpr std::uint64_t folded {0};
#else
constexpr std::uint64_t folded {std::bit_cast<std::uint64_t>(snan_v + 1.0)};
#endif

int main()
{
    const double r {sn::opaque(snan_v) + sn::opaque(1.0)};
    std::printf("operand 0x%016llx folded 0x%016llx runtime 0x%016llx\n",
                static_cast<unsigned long long>(std::bit_cast<std::uint64_t>(snan_v)), static_cast<unsigned long long>(folded),
                static_cast<unsigned long long>(std::bit_cast<std::uint64_t>(r)));
    return 0;
}
