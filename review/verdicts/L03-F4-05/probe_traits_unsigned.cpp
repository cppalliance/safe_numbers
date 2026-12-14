// Probe: what the standard library says about unsigned _BitInt, with no safe_numbers header.
#include <concepts>
#include <cstdio>
#include <limits>
#include <type_traits>

int main()
{
    using ub7 = unsigned _BitInt(7);
    using sb7 = _BitInt(7);
    using ub17 = unsigned _BitInt(17);

    std::printf("sizeof ub7=%zu sb7=%zu ub17=%zu\n", sizeof(ub7), sizeof(sb7), sizeof(ub17));
    std::printf("is_unsigned ub7=%d is_signed sb7=%d\n", static_cast<int>(std::is_unsigned_v<ub7>), static_cast<int>(std::is_signed_v<sb7>));
    std::printf("is_integral ub7=%d sb7=%d\n", static_cast<int>(std::is_integral_v<ub7>), static_cast<int>(std::is_integral_v<sb7>));
    std::printf("unsigned_integral ub7=%d signed_integral sb7=%d\n", static_cast<int>(std::unsigned_integral<ub7>), static_cast<int>(std::signed_integral<sb7>));
    std::printf("numeric_limits<ub7> specialized=%d digits=%d max=%lld\n",
                static_cast<int>(std::numeric_limits<ub7>::is_specialized), std::numeric_limits<ub7>::digits,
                static_cast<long long>(std::numeric_limits<ub7>::max()));
    std::printf("numeric_limits<ub17> specialized=%d digits=%d max=%lld\n",
                static_cast<int>(std::numeric_limits<ub17>::is_specialized), std::numeric_limits<ub17>::digits,
                static_cast<long long>(std::numeric_limits<ub17>::max()));
    return 0;
}
