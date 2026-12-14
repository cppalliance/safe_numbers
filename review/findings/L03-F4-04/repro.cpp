// L03-F4-04: with -std=c++23 or later std::numeric_limits of every safe type has no has_denorm
// and no has_denorm_loss member, although the specialization of the basis type still has them.
//
// run.sh builds this TU with -std=c++23.
// Without SN_FORM it is the control: the two members of the builtin types, and another delegated
// constant of the safe types, must build under C++23.
// With -DSN_FORM=<1..5> it adds one use of the member on a safe type and compares it with the
// member of the basis type. run.sh builds every variant; a variant that does not build is the
// violation.

#include <boost/safe_numbers.hpp>

#include <cstdint>
#include <cstdio>
#include <limits>

using namespace boost::safe_numbers;

namespace
{

int control()
{
    auto bad {0};
    if (std::numeric_limits<std::uint8_t>::has_denorm != std::denorm_absent || std::numeric_limits<std::int32_t>::has_denorm_loss ||
        std::numeric_limits<double>::has_denorm != std::denorm_present)
    {
        std::printf("VIOLATION: control: the builtin types do not have the expected has_denorm values\n");
        ++bad;
    }
    if (std::numeric_limits<u8>::digits != std::numeric_limits<std::uint8_t>::digits ||
        std::numeric_limits<f64>::has_infinity != std::numeric_limits<double>::has_infinity ||
        std::numeric_limits<bounded_uint<0U, 100U>>::digits != std::numeric_limits<std::uint8_t>::digits)
    {
        std::printf("VIOLATION: control: a delegated constant of a safe type differs from the basis type\n");
        ++bad;
    }
    return bad;
}

#ifdef SN_FORM

int probe()
{
#if SN_FORM == 1
    const char* what {"std::numeric_limits<u8>::has_denorm"};
    const auto same {std::numeric_limits<u8>::has_denorm == std::numeric_limits<std::uint8_t>::has_denorm};
#elif SN_FORM == 2
    const char* what {"std::numeric_limits<i32>::has_denorm_loss"};
    const auto same {std::numeric_limits<i32>::has_denorm_loss == std::numeric_limits<std::int32_t>::has_denorm_loss};
#elif SN_FORM == 3
    const char* what {"std::numeric_limits<f64>::has_denorm"};
    const auto same {std::numeric_limits<f64>::has_denorm == std::numeric_limits<double>::has_denorm};
#elif SN_FORM == 4
    const char* what {"std::numeric_limits<sat_u128>::has_denorm"};
    const auto same {std::numeric_limits<sat_u128>::has_denorm == std::numeric_limits<boost::int128::uint128>::has_denorm};
#elif SN_FORM == 5
    const char* what {"std::numeric_limits<bounded_uint<0U, 100U>>::has_denorm"};
    const auto same {std::numeric_limits<bounded_uint<0U, 100U>>::has_denorm == std::numeric_limits<std::uint8_t>::has_denorm};
#else
#error "SN_FORM must be 1..5"
#endif
    if (!same)
    {
        std::printf("VIOLATION: %s differs from the member of the basis type\n", what);
        return 1;
    }
    return 0;
}

#endif // SN_FORM

} // namespace

int main()
{
#if __cplusplus <= 202002L
    std::printf("setup problem: this reproducer must be built with -std=c++23 or later\n");
    return 2;
#else
    auto bad {control()};
#ifdef SN_FORM
    bad += probe();
#endif
    return bad == 0 ? 0 : 1;
#endif
}
