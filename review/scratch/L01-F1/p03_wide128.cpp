// Probe: 128-bit stream extraction vs u64 extraction on the same text (narrow and wide)
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <sstream>
#include <string>
#include <cstdio>
#include <iomanip>
#include <stdexcept>

using namespace boost::safe_numbers;

template <class T>
std::string show(const T& v)
{
    std::ostringstream os;
    os << v;
    return os.str();
}

template <class CharT>
std::string narrow_rest(std::basic_istream<CharT>& is)
{
    is.clear();
    std::basic_string<CharT> rest {};
    std::getline(is, rest);
    std::string out {};
    for (auto c : rest)
    {
        char buf[16];
        if (static_cast<unsigned long>(c) < 128)
        {
            out += static_cast<char>(c);
        }
        else
        {
            std::snprintf(buf, sizeof(buf), "\\u%04lx", static_cast<unsigned long>(c));
            out += buf;
        }
    }
    return out;
}

template <class T, class CharT, class Manip>
std::string run(const std::basic_string<CharT>& text, Manip m)
{
    std::basic_istringstream<CharT> is {text};
    m(is);
    T v {};
    std::string outcome {};
    try
    {
        is >> v;
        outcome = std::string {"fail="} + (is.fail() ? "1" : "0") + " eof=" + (is.eof() ? "1" : "0");
    }
    catch (const std::exception& e)
    {
        outcome = std::string {"THROW "} + e.what();
    }
    return "value=" + show(v) + " " + outcome + " rest=\"" + narrow_rest(is) + "\"";
}

template <class CharT, class Manip>
void cmp(const char* label, const std::basic_string<CharT>& text, Manip m)
{
    const auto a {run<u64, CharT>(text, m)};
    const auto b {run<u128, CharT>(text, m)};
    const auto c {run<i64, CharT>(text, m)};
    const auto d {run<i128, CharT>(text, m)};
    std::printf("%s\n   u64 : %s\n   u128: %s %s\n   i64 : %s\n   i128: %s %s\n", label, a.c_str(), b.c_str(), a == b ? "" : "  <-- DIFF", c.c_str(), d.c_str(), c == d ? "" : "  <-- DIFF");
}

int main()
{
    const auto none = [](std::ios_base&) {};
    const auto hex = [](std::ios_base& s) { s.setf(std::ios_base::hex, std::ios_base::basefield); };
    const auto oct = [](std::ios_base& s) { s.setf(std::ios_base::oct, std::ios_base::basefield); };
    const auto nobase = [](std::ios_base& s) { s.unsetf(std::ios_base::basefield); };
    const auto noskip = [](std::ios_base& s) { s.unsetf(std::ios_base::skipws); };

    // wide: non-digit code points whose low byte is an ASCII digit
    cmp<wchar_t>("wide U+0431 U+0432 U+0433", std::wstring {L"бвг"}, none);
    cmp<wchar_t>("wide U+0131", std::wstring {L"ı"}, none);
    cmp<wchar_t>("wide 12 U+0433", std::wstring {L"12г"}, none);
    cmp<wchar_t>("wide U+FF11 (fullwidth 1)", std::wstring {L"１"}, none);
    cmp<wchar_t>("wide U+012D then 5 (low byte '-')", std::wstring {L"ĭ5"}, none);
    cmp<wchar_t>("wide plain 123", std::wstring {L"123"}, none);
    cmp<wchar_t>("wide 1 U+0100 2 (low byte NUL)", std::wstring {L"1Ā2"}, none);
    cmp<wchar_t>("wide hex U+0141 (low byte 'A')", std::wstring {L"Ł"}, hex);

    // narrow: long tokens
    cmp<char>("130 zeros then 123", std::string(130, '0') + "123", none);
    cmp<char>("128 zeros then 7", std::string(128, '0') + "7", none);
    cmp<char>("129 zeros then 7", std::string(129, '0') + "7", none);
    cmp<char>("200 nines", std::string(200, '9'), none);

    // basefield
    cmp<char>("basefield cleared 0x1A", std::string {"0x1A"}, nobase);
    cmp<char>("basefield cleared 017", std::string {"017"}, nobase);
    cmp<char>("basefield cleared 17", std::string {"17"}, nobase);
    cmp<char>("hex 0x1A", std::string {"0x1A"}, hex);
    cmp<char>("hex 1A", std::string {"1A"}, hex);
    cmp<char>("hex 0X1a", std::string {"0X1a"}, hex);
    cmp<char>("hex 0x", std::string {"0x"}, hex);
    cmp<char>("hex 0xg", std::string {"0xg"}, hex);
    cmp<char>("hex -0x1A", std::string {"-0x1A"}, hex);
    cmp<char>("hex ffffffffffffffff", std::string {"ffffffffffffffff"}, hex);
    cmp<char>("oct 017", std::string {"017"}, oct);
    cmp<char>("oct 08", std::string {"08"}, oct);
    cmp<char>("oct 8", std::string {"8"}, oct);
    cmp<char>("dec 0x10", std::string {"0x10"}, none);
    cmp<char>("dec 12,345", std::string {"12,345"}, none);
    cmp<char>("dec 1'000", std::string {"1'000"}, none);
    cmp<char>("dec 12.5", std::string {"12.5"}, none);
    cmp<char>("dec 1e3", std::string {"1e3"}, none);
    cmp<char>("dec +5", std::string {"+5"}, none);
    cmp<char>("dec --5", std::string {"--5"}, none);
    cmp<char>("dec -", std::string {"-"}, none);
    cmp<char>("noskipws ' 5'", std::string {" 5"}, noskip);
    cmp<char>("noskipws '5 6'", std::string {"5 6"}, noskip);
    cmp<char>("dec 5 then tab 6", std::string {"5\t6"}, none);
    cmp<char>("dec 007", std::string {"007"}, none);
    cmp<char>("dec 18446744073709551615", std::string {"18446744073709551615"}, none);
    cmp<char>("dec 9223372036854775807", std::string {"9223372036854775807"}, none);
    return 0;
}
