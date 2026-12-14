// L01-F1-03 controls. Each line must print "ok"; a "CONTROL FAILED" line means the
// minimized test or its reading of the standard is wrong. Returns 1 on any control failure.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdio>
#include <sstream>
#include <string>

using namespace boost::safe_numbers;

auto report(const char* what, const bool ok) -> int
{
    std::printf("%s: %s\n", ok ? "ok" : "CONTROL FAILED", what);
    return ok ? 0 : 1;
}

int main()
{
    auto bad {0};

    const std::wstring letters {static_cast<wchar_t>(0x0431), static_cast<wchar_t>(0x0432), static_cast<wchar_t>(0x0433)};

    // 1. Wide ASCII digits into u128: wide streams work at all
    {
        std::wistringstream is {std::wstring {L'1', L'2', L'3'}};
        u128 v {7};
        is >> v;
        bad |= report("u128 >> L\"123\" stores 123, stream good", !is.fail() && v == u128 {123});
    }

    // 2. The same Cyrillic text into the builtin: the standard says fail, value 0
    {
        std::wistringstream is {letters};
        unsigned long long v {7};
        is >> v;
        bad |= report("unsigned long long >> Cyrillic sets the fail bit and stores 0", is.fail() && v == 0ULL);
    }

    // 3. The same Cyrillic text into u64: the library's own 64-bit type fails
    {
        std::wistringstream is {letters};
        u64 v {7};
        is >> v;
        bad |= report("u64 >> Cyrillic sets the fail bit", is.fail());
    }

    // 4. The same for i64
    {
        std::wistringstream is {letters};
        i64 v {7};
        is >> v;
        bad |= report("i64 >> Cyrillic sets the fail bit", is.fail());
    }

    // 5. Narrow letters into u128: invalid text is detected on a narrow stream
    {
        std::istringstream is {std::string {"abc"}};
        u128 v {7};
        is >> v;
        bad |= report("u128 >> \"abc\" (narrow) sets the fail bit", is.fail());
    }

    // 6. Wide ASCII letters into u128: invalid text is detected on a wide stream when no aliasing is possible
    {
        std::wistringstream is {std::wstring {L'a', L'b', L'c'}};
        u128 v {7};
        is >> v;
        bad |= report("u128 >> L\"abc\" sets the fail bit", is.fail());
    }

    // 7. U+0440: a Cyrillic letter whose low byte 0x40 is '@', not a digit. Must fail and does.
    {
        std::wistringstream is {std::wstring {static_cast<wchar_t>(0x0440)}};
        u128 v {7};
        is >> v;
        bad |= report("u128 >> {U+0440} (low byte '@') sets the fail bit", is.fail());
    }

    // 8. The narrowing the mechanism rests on: defined in C++20, low byte kept
    bad |= report("static_cast<char>(wchar_t 0x0431) == '1'", static_cast<char>(static_cast<wchar_t>(0x0431)) == '1');

    return bad;
}
