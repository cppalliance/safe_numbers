// Conversions between the 128-bit safe types and the builtin __int128 types (strict -std=c++20)
#include <boost/safe_numbers.hpp>
#include <cstdio>
#include <type_traits>
using namespace boost::safe_numbers;
int main()
{
    std::printf("is_unsigned<unsigned __int128>=%d is_signed<__int128>=%d is_integral<__int128>=%d\n",
                (int)std::is_unsigned_v<unsigned __int128>, (int)std::is_signed_v<__int128>, (int)std::is_integral_v<__int128>);
#ifdef TRY_U
    const auto a {static_cast<unsigned __int128>(u128{boost::int128::uint128{1, 2}})};
    std::printf("u128 -> unsigned __int128 ok %d\n", (int)(a >> 64));
#endif
#ifdef TRY_I
    const auto b {static_cast<__int128>(i128{boost::int128::int128{-1, 2}})};
    std::printf("i128 -> __int128 ok %d\n", (int)(b >> 64));
#endif
#ifdef TRY_N
    const auto c {static_cast<unsigned __int128>(u64{5})};
    std::printf("u64 -> unsigned __int128 ok %d\n", (int)c);
#endif
    return 0;
}
