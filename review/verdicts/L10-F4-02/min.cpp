// L10-F4-02 minimized by the validator. No harness headers.
// Default build: the single statement under test. It is rejected by the compiler today.
//   expected by the claim: builds, and a == 13 afterwards (10 + 3).
// -DMIN_CONTROL: the sibling forms with the same operand, which all build and return 0.
// -DMIN_UNWRAPPED: the same statement with the wrapper removed, which builds and returns 0.

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <cstdint>
#include <functional>

using boost::safe_numbers::u32;

int main()
{
    u32 a {std::uint32_t {10}};
    u32 b {std::uint32_t {3}};

#if defined(MIN_CONTROL)
    // Binary operator through the wrapper: 10 + 3
    if (static_cast<std::uint32_t>(a + std::ref(b)) != 13U)
    {
        return 2;
    }

    // Bitwise compound assignment through the wrapper: 10 & 3
    u32 c {std::uint32_t {10}};
    c &= std::ref(b);
    if (static_cast<std::uint32_t>(c) != 2U)
    {
        return 2;
    }

    // Shift compound assignment through the wrapper: 10 << 3
    u32 d {std::uint32_t {10}};
    d <<= std::ref(b);
    if (static_cast<std::uint32_t>(d) != 80U)
    {
        return 2;
    }

    return 0;
#elif defined(MIN_UNWRAPPED)
    a += b;
    return static_cast<std::uint32_t>(a) == 13U ? 0 : 1;
#else
    a += std::ref(b);
    return static_cast<std::uint32_t>(a) == 13U ? 0 : 1;
#endif
}
