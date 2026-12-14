// L03-F1-01, validator cross-check of the expected values with cpp_int (PLAN 2.1).
// Realistic 128-bit constants: the values need more than 64 bits, so _u64 cannot hold them.

#include <boost/safe_numbers/literals.hpp>
#include <boost/multiprecision/cpp_int.hpp>
#include <cstdint>
#include <iostream>
#include <string>

using namespace boost::safe_numbers;
using namespace boost::safe_numbers::literals;
using boost::multiprecision::cpp_int;

namespace
{

// Exact value of a u128 from the two words of its basis
auto exact(const u128 v) -> cpp_int
{
    const auto b {static_cast<boost::int128::uint128>(v)};
    return (cpp_int {b.high} << 64) + cpp_int {b.low};
}

// Language value of an integer token: digit separators removed, prefix read by cpp_int
auto language_value(std::string token) -> cpp_int
{
    std::string digits {};
    for (const auto c : token)
    {
        if (c != '\'')
        {
            digits.push_back(c);
        }
    }

    return cpp_int {digits};
}

int bad {0};

void row(const char* token, const u128 got)
{
    const auto want {language_value(token)};
    const auto have {exact(got)};
    if (have != want)
    {
        ++bad;
        std::cout << "VIOLATION: " << token << "_u128 returned " << have << "; cpp_int value of the token: " << want << '\n';
    }
}

} // namespace

int main()
{
    row("340282366920938463463374607431768211455", 340282366920938463463374607431768211455_u128);
    row("0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF", 0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF_u128);
    row("1'000'000'000'000'000'000'000", 1'000'000'000'000'000'000'000_u128);
    row("340'282'366'920'938'463'463'374'607'431'768'211'455", 340'282'366'920'938'463'463'374'607'431'768'211'455_u128);
    row("0xFF", 0xFF_u128);
    row("1'000", 1'000_u128);

    if (bad != 0)
    {
        std::cout << bad << " violations\n";
        return 1;
    }

    std::cout << "ok\n";
    return 0;
}
