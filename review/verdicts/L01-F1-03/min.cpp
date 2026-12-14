// L01-F1-03 minimized. u128 and i128 extraction from a wide stream takes a wide character
// whose low byte is an ASCII digit (or '-') as that ASCII character.
// Contract C.IO.IN.3: text that is not a number must set the fail bit.
// Returns 1 when the contract is violated, 0 when it holds.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdio>
#include <sstream>
#include <string>

using namespace boost::safe_numbers;

int main()
{
    auto bad {0};

    // U+0431 U+0432 U+0433: three Cyrillic letters, no digit. Low bytes are 0x31 0x32 0x33.
    const std::wstring letters {static_cast<wchar_t>(0x0431), static_cast<wchar_t>(0x0432), static_cast<wchar_t>(0x0433)};

    {
        std::wistringstream is {letters};
        u128 v {7};
        is >> v;

        // Expected: fail bit set. A stored 123 with the stream good is the violation.
        if (!is.fail())
        {
            std::printf("VIOLATION: u128 >> {U+0431 U+0432 U+0433}: fail bit clear, value==123 is %d, eof=%d\n",
                        static_cast<int>(v == u128 {123}), static_cast<int>(is.eof()));
            bad = 1;
        }
    }

    {
        std::wistringstream is {letters};
        i128 v {7};
        is >> v;

        if (!is.fail())
        {
            std::printf("VIOLATION: i128 >> {U+0431 U+0432 U+0433}: fail bit clear, value==123 is %d\n",
                        static_cast<int>(v == i128 {123}));
            bad = 1;
        }
    }

    // U+4E2D U+4E35: two CJK ideographs, no sign and no digit. Low bytes are 0x2D ('-') and 0x35 ('5').
    {
        const std::wstring cjk {static_cast<wchar_t>(0x4E2D), static_cast<wchar_t>(0x4E35)};
        std::wistringstream is {cjk};
        i128 v {7};
        is >> v;

        if (!is.fail())
        {
            std::printf("VIOLATION: i128 >> {U+4E2D U+4E35}: fail bit clear, value==-5 is %d\n",
                        static_cast<int>(v == i128 {-5}));
            bad = 1;
        }
    }

    // "12" then U+0433: the number is 12 and the letter must stay in the stream (C.IO.IN.1)
    {
        const std::wstring mixed {L'1', L'2', static_cast<wchar_t>(0x0433)};
        std::wistringstream is {mixed};
        u128 v {7};
        is >> v;

        if (is.fail() || !(v == u128 {12}))
        {
            std::printf("VIOLATION: u128 >> {'1' '2' U+0433}: fail=%d, value==12 is %d, value==123 is %d\n",
                        static_cast<int>(is.fail()), static_cast<int>(v == u128 {12}), static_cast<int>(v == u128 {123}));
            bad = 1;
        }
    }

    if (bad == 0)
    {
        std::printf("ok: contract holds\n");
    }

    return bad;
}
