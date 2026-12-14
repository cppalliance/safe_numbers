// Independent check of the literal expected values in min.cpp. No library headers.
#include <cstdint>
#include <cstdio>

// Naive reversal of the low n bits of x.
static auto rev(std::uint64_t x, int n) -> std::uint64_t
{
    std::uint64_t r {0};
    for (int i {0}; i < n; ++i)
    {
        if ((x >> i) & 1U)
        {
            r |= std::uint64_t {1} << (n - 1 - i);
        }
    }
    return r;
}

int main()
{
    std::printf("rev8(0x01)        = 0x%llX\n", static_cast<unsigned long long>(rev(0x01U, 8)));
    std::printf("rev8(0x12)        = 0x%llX\n", static_cast<unsigned long long>(rev(0x12U, 8)));
    std::printf("rev16(0x1234)     = 0x%llX\n", static_cast<unsigned long long>(rev(0x1234U, 16)));
    std::printf("rev32(0x12345678) = 0x%llX\n", static_cast<unsigned long long>(rev(0x12345678U, 32)));
    std::printf("rev32(1)          = 0x%llX (INT32_MIN bit pattern 0x80000000)\n", static_cast<unsigned long long>(rev(1U, 32)));
    std::printf("rev64(1)          = 0x%llX (INT64_MIN bit pattern 0x8000000000000000)\n", static_cast<unsigned long long>(rev(1U, 64)));
    return 0;
}
