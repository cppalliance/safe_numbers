// L02-F1-02 validator minimization.
// C.UTIL.RANDOM.1: every draw v of uniform_int_distribution<SafeT>{a, b} satisfies a <= v <= b.
// Bounds are decimal literals in cpp_int; each draw is rebuilt from its two 64-bit words.
// Exit 1 and "VIOLATION" when a draw is outside [a, b].

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/random.hpp>
#include <boost/multiprecision/cpp_int.hpp>

#include <cstdint>
#include <iostream>
#include <random>

using boost::multiprecision::cpp_int;
using namespace boost::safe_numbers;

namespace
{

// Exact value of a 128-bit two's-complement pattern given as (high, low).
auto from_words(const std::uint64_t high, const std::uint64_t low, const bool is_signed) -> cpp_int
{
    cpp_int r {high};
    r <<= 64;
    r += low;
    if (is_signed && (high >> 63U) != 0U)
    {
        r -= cpp_int {1} << 128;
    }
    return r;
}

} // namespace

int main()
{
    auto bad {0};

    // Case 1: i128 in [INT64_MIN, INT64_MAX], std::mt19937.
    {
        const cpp_int lo {"-9223372036854775808"};
        const cpp_int hi {"9223372036854775807"};
        std::mt19937 eng {42};
        boost::random::uniform_int_distribution<i128> dist {i128 {INT64_MIN}, i128 {INT64_MAX}};
        auto out {0};
        auto lib_out {0};
        cpp_int first {};
        for (int i {0}; i < 1000; ++i)
        {
            const auto v {dist(eng)};
            const auto raw {static_cast<boost::int128::int128>(v)};
            const auto exact {from_words(static_cast<std::uint64_t>(raw.high), raw.low, true)};
            if (i == 0)
            {
                first = exact;
            }
            if (exact < lo || exact > hi)
            {
                ++out;
            }
            // The clause as written, with the library's own comparison.
            if (!(dist.a() <= v && v <= dist.b()))
            {
                ++lib_out;
            }
        }
        std::cout << "i128 [-2^63, 2^63-1] mt19937: first=" << first << " out=" << out << " lib_out=" << lib_out << "\n";
        if (out != 0 || lib_out != 0)
        {
            std::cout << "VIOLATION: i128 draws outside [-9223372036854775808, 9223372036854775807]: " << out
                      << " of 1000\n";
            ++bad;
        }
    }

    // Case 2: u128 in [2^64, 2^65 - 1], std::mt19937.
    {
        const cpp_int lo {"18446744073709551616"};
        const cpp_int hi {"36893488147419103231"};
        std::mt19937 eng {42};
        const u128 a {boost::int128::uint128 {1U, 0U}};
        const u128 b {boost::int128::uint128 {1U, UINT64_MAX}};
        boost::random::uniform_int_distribution<u128> dist {a, b};
        auto out {0};
        auto lib_out {0};
        cpp_int first {};
        for (int i {0}; i < 1000; ++i)
        {
            const auto v {dist(eng)};
            const auto raw {static_cast<boost::int128::uint128>(v)};
            const auto exact {from_words(raw.high, raw.low, false)};
            if (i == 0)
            {
                first = exact;
            }
            if (exact < lo || exact > hi)
            {
                ++out;
            }
            if (!(dist.a() <= v && v <= dist.b()))
            {
                ++lib_out;
            }
        }
        std::cout << "u128 [2^64, 2^65-1] mt19937: first=" << first << " out=" << out << " lib_out=" << lib_out << "\n";
        if (out != 0 || lib_out != 0)
        {
            std::cout << "VIOLATION: u128 draws outside [18446744073709551616, 36893488147419103231]: " << out
                      << " of 1000\n";
            ++bad;
        }
    }

    return bad != 0 ? 1 : 0;
}
