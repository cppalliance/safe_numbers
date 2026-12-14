#include <boost/safe_numbers.hpp>
#include <cstdio>
#include <type_traits>
using namespace boost::safe_numbers;
template <typename From, typename To>
concept casts = requires(From f) { static_cast<To>(f); };
int main()
{
    std::printf("char is %s, wchar_t is %s\n", std::is_signed_v<char> ? "signed" : "unsigned", std::is_signed_v<wchar_t> ? "signed" : "unsigned");
    std::printf("u8 -> char: %d, i8 -> char: %d, u32 -> wchar_t: %d, i32 -> wchar_t: %d, u8 -> bool: %d, i32 -> double: %d\n",
                static_cast<int>(casts<u8, char>), static_cast<int>(casts<i8, char>), static_cast<int>(casts<u32, wchar_t>),
                static_cast<int>(casts<i32, wchar_t>), static_cast<int>(casts<u8, bool>), static_cast<int>(casts<i32, double>));
    const u8 x {std::uint8_t {65}};
#if defined(__CHAR_UNSIGNED__)
    std::printf("static_cast<char>(u8 {65}) = '%c'\n", static_cast<char>(x));
#endif
    if (x) { std::printf("if (u8 {65}) is true\n"); }
    return 0;
}
