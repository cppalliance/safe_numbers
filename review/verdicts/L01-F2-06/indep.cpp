// Independent check of the expected values in L01-F2-06 with cpp_int and builtins only.
// No safe_numbers or Boost.Int128 header is included.

#include <boost/multiprecision/cpp_int.hpp>
#include <cstdio>
#include <ios>
#include <sstream>
#include <string>

int main()
{
    using boost::multiprecision::cpp_int;

    int bad {0};

    // The magnitudes the reproducer expects, as exact integers
    const cpp_int two_64 {cpp_int {1} << 64};
    const cpp_int i128_max {(cpp_int {1} << 127) - 1};

    if (two_64.str() != "18446744073709551616")
    {
        ++bad;
    }

    if (i128_max.str() != "170141183460469231731687303715884105727")
    {
        ++bad;
    }

    // Builtin extraction reads a leading '+' in dec and in hex
    {
        std::istringstream is {"+5"};
        long long v {9};
        is >> v;
        if (is.fail() || v != 5)
        {
            ++bad;
        }
    }

    {
        std::istringstream is {" +5"};
        unsigned long long v {9};
        is >> v;
        if (is.fail() || v != 5U)
        {
            ++bad;
        }
    }

    {
        std::istringstream is {"+1a"};
        long long v {9};
        is >> std::hex >> v;
        if (is.fail() || v != 26)
        {
            ++bad;
        }
    }

    // Builtin showpos output carries the '+', and it reads back
    {
        std::ostringstream os;
        os << std::showpos << 9223372036854775807LL;
        std::istringstream is {os.str()};
        long long v {9};
        is >> v;
        if (os.str() != "+9223372036854775807" || is.fail() || v != 9223372036854775807LL)
        {
            ++bad;
        }
    }

    std::printf("independent expectations %s\n", bad == 0 ? "hold" : "FAIL");
    return bad == 0 ? 0 : 1;
}
