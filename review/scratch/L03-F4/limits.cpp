// Scouting: numeric_limits members that the docs list (limits.adoc:46-100).
#include <boost/safe_numbers.hpp>
#include <limits>
#include <cstdint>
using namespace boost::safe_numbers;

int main()
{
#if CASE == 0 // control: digits
    return std::numeric_limits<u8>::digits == 8 ? 0 : 1;
#elif CASE == 1 // numeric_limits<u8>::has_denorm
    return std::numeric_limits<u8>::has_denorm == std::numeric_limits<std::uint8_t>::has_denorm ? 0 : 1;
#elif CASE == 2 // numeric_limits<u8>::has_denorm_loss
    return std::numeric_limits<u8>::has_denorm_loss == std::numeric_limits<std::uint8_t>::has_denorm_loss ? 0 : 1;
#elif CASE == 3 // numeric_limits<f64>::has_denorm
    return std::numeric_limits<f64>::has_denorm == std::numeric_limits<double>::has_denorm ? 0 : 1;
#elif CASE == 4 // numeric_limits<bounded_uint>::has_denorm
    return std::numeric_limits<bounded_uint<0U, 100U>>::has_denorm == std::denorm_absent ? 0 : 1;
#elif CASE == 5 // control for 1-4: the builtin has the member
    return std::numeric_limits<std::uint8_t>::has_denorm == std::denorm_absent && !std::numeric_limits<double>::has_denorm_loss ? 0 : 1;
#elif CASE == 6 // static_assert(noexcept(numeric_limits<u8>::min()))
    static_assert(noexcept(std::numeric_limits<u8>::min()));
    static_assert(noexcept(std::numeric_limits<u8>::max()));
    static_assert(noexcept(std::numeric_limits<i64>::lowest()));
    static_assert(noexcept(std::numeric_limits<f64>::infinity()));
    return 0;
#elif CASE == 7 // control: builtin noexcept
    static_assert(noexcept(std::numeric_limits<std::uint8_t>::min()));
    return 0;
#elif CASE == 8 // numeric_limits<const u8> and volatile
    static_assert(std::numeric_limits<const u8>::is_specialized);
    static_assert(std::numeric_limits<const u8>::digits == 8);
    static_assert(std::numeric_limits<volatile i16>::digits == 15);
    static_assert(std::numeric_limits<const volatile f32>::digits == 24);
    return 0;
#elif CASE == 9 // numeric_limits<const bounded_uint>
    static_assert(std::numeric_limits<const bounded_uint<0U, 100U>>::is_specialized);
    return std::numeric_limits<const bounded_uint<0U, 100U>>::max() == bounded_uint<0U, 100U> {std::uint8_t {100}} ? 0 : 1;
#endif
}
