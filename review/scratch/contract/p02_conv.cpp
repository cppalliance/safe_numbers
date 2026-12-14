#include <boost/safe_numbers.hpp>
#include <iostream>
#include <type_traits>
#include <concepts>
using namespace boost::safe_numbers;

template <typename To, typename From>
concept explicitly_convertible = requires(From f) { static_cast<To>(f); };

#define SHOW(expr) std::cout << #expr << " = " << (expr) << "\n"

int main()
{
    std::cout << std::boolalpha;
    // conversions to bool / char types / floats
    SHOW((explicitly_convertible<bool, u32>));
    SHOW((explicitly_convertible<bool, u8>));
    SHOW((explicitly_convertible<char, u8>));
    SHOW((explicitly_convertible<unsigned char, u32>));
    SHOW((explicitly_convertible<char8_t, u8>));
    SHOW((explicitly_convertible<char16_t, u16>));
    SHOW((explicitly_convertible<wchar_t, u32>));
    SHOW((explicitly_convertible<wchar_t, i32>));
    SHOW((explicitly_convertible<signed char, i8>));
    SHOW((explicitly_convertible<char, i8>));
    SHOW((explicitly_convertible<double, i64>));
    SHOW((explicitly_convertible<float, i64>));
    SHOW((explicitly_convertible<long double, i32>));
    SHOW((explicitly_convertible<double, u64>));
    SHOW((explicitly_convertible<bool, i32>));
    SHOW((explicitly_convertible<std::uint32_t, i32>));
    SHOW((explicitly_convertible<std::int32_t, u32>));
    SHOW((explicitly_convertible<u32, i32>));
    SHOW((explicitly_convertible<i32, u32>));
    SHOW((explicitly_convertible<u16, u8>));
    SHOW((explicitly_convertible<u8, u16>));
    SHOW((explicitly_convertible<i32, i16>));
    SHOW((explicitly_convertible<sat_u8, u8>));
    SHOW((explicitly_convertible<u8, sat_u8>));
    SHOW((explicitly_convertible<int, f32>));
    SHOW((explicitly_convertible<double, f32>));
    SHOW((explicitly_convertible<float, f64>));
    SHOW((explicitly_convertible<f64, f32>));
    SHOW((explicitly_convertible<unsigned __int128, u128>));
    SHOW((explicitly_convertible<__int128, i128>));
    SHOW((explicitly_convertible<unsigned long, u64>));
    SHOW((explicitly_convertible<unsigned long long, u64>));
    SHOW((explicitly_convertible<long, i64>));
    SHOW((explicitly_convertible<long long, i64>));
    // contextual bool
    SHOW((std::is_constructible_v<bool, u32>));
    // construction from other builtin types
    SHOW((std::is_constructible_v<u8, int>));
    SHOW((std::is_constructible_v<u8, double>));
    SHOW((std::is_constructible_v<u8, bool>));
    SHOW((std::is_constructible_v<u8, char>));
    SHOW((std::is_constructible_v<i8, unsigned long long>));
    SHOW((std::is_constructible_v<f32, double>));
    SHOW((std::is_constructible_v<f32, int>));
    SHOW((std::is_constructible_v<f32, bool>));
    SHOW((std::is_convertible_v<int, u8>));
    SHOW((std::is_convertible_v<std::uint8_t, u8>));
    SHOW((std::is_convertible_v<u8, std::uint8_t>));
    SHOW((std::is_convertible_v<u8, u16>));
    // traits / concepts on types
    SHOW((std::is_trivially_copyable_v<u32>));
    SHOW((std::totally_ordered<u32>));
    SHOW((std::regular<u32>));
    SHOW((std::regular<f32>));
    SHOW((std::totally_ordered<f32>));
    SHOW(sizeof(u8)); SHOW(sizeof(u128)); SHOW(sizeof(f32));
    SHOW((std::numeric_limits<u8>::is_modulo));
    SHOW((std::numeric_limits<sat_u8>::is_modulo));
    SHOW((std::numeric_limits<sat_u8>::is_specialized));
    SHOW((std::numeric_limits<i8>::is_modulo));
    SHOW((std::numeric_limits<u8>::digits10)); SHOW((std::numeric_limits<u8>::max_digits10));
    SHOW((std::numeric_limits<u64>::digits10)); SHOW((std::numeric_limits<u64>::max_digits10));
    SHOW((std::numeric_limits<u128>::digits10)); SHOW((std::numeric_limits<u128>::max_digits10));
    SHOW((std::numeric_limits<u128>::digits));
    SHOW((std::numeric_limits<u32>::traps));
    SHOW((std::numeric_limits<u8>::round_style == std::round_toward_zero));
    return 0;
}
