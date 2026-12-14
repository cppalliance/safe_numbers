// Probe: are has_denorm / has_denorm_loss still members of std::numeric_limits in this mode,
// and does the standard library warn when they are read?
#include <cstdint>
#include <cstdio>
#include <limits>

int main()
{
    const auto a {std::numeric_limits<std::uint8_t>::has_denorm == std::denorm_absent};
    const auto b {std::numeric_limits<std::int32_t>::has_denorm_loss == false};
    const auto c {std::numeric_limits<double>::has_denorm == std::denorm_present};
    std::printf("__cplusplus=%ld u8.has_denorm==absent:%d i32.has_denorm_loss==false:%d double.has_denorm==present:%d\n",
                static_cast<long>(__cplusplus), a, b, c);
    return (a && b && c) ? 0 : 1;
}
