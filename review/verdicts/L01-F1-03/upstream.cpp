// L01-F1-03 upstream isolation: the same extraction with only the Boost.Int128 header.
// Returns 1 when uint128 or int128 accepts three Cyrillic letters as 123.

#include <boost/int128/int128.hpp>
#include <boost/int128/iostream.hpp>
#include <cstdio>
#include <sstream>
#include <string>

int main()
{
    auto bad {0};

    const std::wstring letters {static_cast<wchar_t>(0x0431), static_cast<wchar_t>(0x0432), static_cast<wchar_t>(0x0433)};

    {
        std::wistringstream is {letters};
        boost::int128::uint128 v {7U};
        is >> v;

        if (!is.fail())
        {
            std::printf("UPSTREAM: uint128 >> Cyrillic: fail bit clear, value==123 is %d\n",
                        static_cast<int>(v == boost::int128::uint128 {123U}));
            bad = 1;
        }
    }

    {
        std::wistringstream is {letters};
        boost::int128::int128 v {7};
        is >> v;

        if (!is.fail())
        {
            std::printf("UPSTREAM: int128 >> Cyrillic: fail bit clear, value==123 is %d\n",
                        static_cast<int>(v == boost::int128::int128 {123}));
            bad = 1;
        }
    }

    if (bad == 0)
    {
        std::printf("ok: Boost.Int128 sets the fail bit\n");
    }

    return bad;
}
