// L01-F1-03: operator>> of u128 and i128 on a wide stream narrows every character with
// static_cast<char> (Boost.Int128 iostream.hpp), so a non-digit wide character whose low byte
// is an ASCII digit, letter or '-' is parsed as that ASCII character. Text that is not a number
// is stored as a number with the stream still good (C.IO.IN.3, C.IO.IN.1).

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdint>
#include <cstdio>
#include <ios>
#include <sstream>
#include <string>

using namespace boost::safe_numbers;

struct outcome
{
    bool failed;
    std::string value;
    std::size_t left;

    auto operator==(const outcome&) const -> bool = default;
};

// Extracts one T from the wide text and reports the fail bit, the value and how many
// wide characters are left unread
template <class T>
auto extract(const std::wstring& text, const bool hex) -> outcome
{
    std::wistringstream is {text};
    if (hex)
    {
        is.setf(std::ios_base::hex, std::ios_base::basefield);
    }

    T v {};
    is >> v;
    const auto failed {is.fail()};

    std::ostringstream os {};
    os << v;

    is.clear();
    std::wstring rest {};
    std::getline(is, rest);

    return {failed, os.str(), rest.size()};
}

// Ref is the builtin reference, Narrow the 64-bit safe type (control), Wide the 128-bit safe type
template <class Ref, class Narrow, class Wide>
auto check(const char* wide_name, const char* what, const std::wstring& text, const bool hex = false) -> int
{
    const auto ref {extract<Ref>(text, hex)};
    const auto narrow {extract<Narrow>(text, hex)};
    const auto wide {extract<Wide>(text, hex)};

    if (!(narrow == ref))
    {
        std::printf("unexpected: the 64-bit safe type disagrees with the builtin for %s\n", what);
        return 0;
    }

    if (wide == ref)
    {
        std::printf("ok: %s >> %s matches the builtin (fail=%d value=%s left=%zu)\n",
                    wide_name, what, static_cast<int>(ref.failed), ref.value.c_str(), ref.left);
        return 0;
    }

    if (!wide.failed)
    {
        std::printf("VIOLATION: %s >> %s stored %s, fail bit clear, %zu characters left; "
                    "builtin and 64-bit safe type: fail=%d value=%s left=%zu\n",
                    wide_name, what, wide.value.c_str(), wide.left,
                    static_cast<int>(ref.failed), ref.value.c_str(), ref.left);
        return 1;
    }

    std::printf("note: %s >> %s set the fail bit; builtin: fail=%d value=%s\n",
                wide_name, what, static_cast<int>(ref.failed), ref.value.c_str());
    return 0;
}

int main()
{
    auto bad {0};

    // Control: plain ASCII digits on a wide stream
    bad |= check<unsigned long long, u64, u128>("u128", "L\"123\"", L"123");

    // Three Cyrillic letters, U+0431 U+0432 U+0433: low bytes are '1' '2' '3'
    bad |= check<unsigned long long, u64, u128>("u128", "L\"\\u0431\\u0432\\u0433\"", L"\u0431\u0432\u0433");
    bad |= check<long long, i64, i128>("i128", "L\"\\u0431\\u0432\\u0433\"", L"\u0431\u0432\u0433");

    // U+0131 (dotless i): low byte is '1'
    bad |= check<unsigned long long, u64, u128>("u128", "L\"\\u0131\"", L"\u0131");

    // A valid number followed by a letter: the letter must stay in the stream
    bad |= check<unsigned long long, u64, u128>("u128", "L\"12\\u0433\"", L"12\u0433");

    // U+012D: low byte is '-', so text with no sign at all becomes a negative number
    bad |= check<long long, i64, i128>("i128", "L\"\\u012D5\"", L"\u012D" L"5");

    // Hex mode, U+0141 (L with stroke): low byte is 'A'
    bad |= check<unsigned long long, u64, u128>("u128", "std::hex, L\"\\u0141\"", L"\u0141", true);

    return bad;
}
