// Hand check for L03-F4-02: the standard traits behind the two conversion constraints
// (type_traits.hpp:26, :29), and what they make of the library types. Secondary evidence only:
// the oracle of the clause is the whole-TU check in min.cpp.
#include <boost/safe_numbers.hpp>
#include <cstdio>
#include <type_traits>

using namespace boost::safe_numbers;

// Targets the unsigned constraint admits on every platform
static_assert(std::is_unsigned_v<bool>);
static_assert(std::is_unsigned_v<char8_t>);
static_assert(std::is_unsigned_v<char16_t>);
static_assert(std::is_unsigned_v<char32_t>);

// Targets the signed constraint admits on every platform
static_assert(std::is_signed_v<float>);
static_assert(std::is_signed_v<double>);
static_assert(std::is_signed_v<long double>);

// Explicit conversions count for is_constructible, not for is_convertible
static_assert(std::is_constructible_v<bool, u8>);
static_assert(std::is_constructible_v<bool, u128>);
static_assert(std::is_constructible_v<bool, sat_u8>);
static_assert((std::is_constructible_v<bool, bounded_uint<0U, 100U>>));
static_assert(std::is_constructible_v<char8_t, u8>);
static_assert(std::is_constructible_v<char16_t, u32>);
static_assert(std::is_constructible_v<char32_t, u32>);
static_assert(std::is_constructible_v<float, i32>);
static_assert(std::is_constructible_v<double, i64>);
static_assert(std::is_constructible_v<long double, i8>);
static_assert(!std::is_convertible_v<u8, bool>);
static_assert(!std::is_constructible_v<bool, i32>);
static_assert(!std::is_constructible_v<float, u32>);
static_assert(!std::is_constructible_v<bool, f64>);

int main()
{
    std::printf("char signed=%d wchar_t signed=%d sizeof(long double)=%zu\n",
                static_cast<int>(std::is_signed_v<char>), static_cast<int>(std::is_signed_v<wchar_t>), sizeof(long double));
    std::printf("char from i32=%d from u8=%d; wchar_t from i32=%d from u32=%d\n",
                static_cast<int>(std::is_constructible_v<char, i32>), static_cast<int>(std::is_constructible_v<char, u8>),
                static_cast<int>(std::is_constructible_v<wchar_t, i32>), static_cast<int>(std::is_constructible_v<wchar_t, u32>));
    return 0;
}
