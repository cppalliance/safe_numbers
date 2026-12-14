#include <bit>
#include <cstdint>
#include <limits>
// The Intel-compiler form of is_true_zero (float_basis.hpp:475-478), on its own
bool true_zero_bits(double val)
{
    constexpr std::uint64_t sign_mask {std::uint64_t{1} << 63};
    const auto bits {std::bit_cast<std::uint64_t>(val)};
    return static_cast<std::uint64_t>(bits & ~sign_mask) == std::uint64_t{0};
}
bool true_zero_bits_f(float val)
{
    constexpr std::uint32_t sign_mask {std::uint32_t{1} << 31};
    const auto bits {std::bit_cast<std::uint32_t>(val)};
    return static_cast<std::uint32_t>(bits & ~sign_mask) == std::uint32_t{0};
}
