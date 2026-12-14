// L01-F1-03 scope probe: prints what other 128-bit forms and other code points do.
// Informational only; always returns 0.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdio>
#include <exception>
#include <sstream>
#include <string>

using namespace boost::safe_numbers;

// Extracts one T from the wide text and prints the fail bit and the value
template <class T>
void probe(const char* name, const std::wstring& text, const bool hex = false)
{
    std::wistringstream is {text};
    if (hex)
    {
        is.setf(std::ios_base::hex, std::ios_base::basefield);
    }

    T v {7};
    try
    {
        is >> v;
    }
    catch (const std::exception& e)
    {
        std::printf("%s: threw %s\n", name, e.what());
        return;
    }

    std::ostringstream os {};
    os << v;
    std::printf("%s: fail=%d value=%s\n", name, static_cast<int>(is.fail()), os.str().c_str());
}

int main()
{
    const std::wstring letters {static_cast<wchar_t>(0x0431), static_cast<wchar_t>(0x0432), static_cast<wchar_t>(0x0433)};

    // Low byte '-' into an unsigned target
    probe<u128>("u128 {U+012D '5'}", std::wstring {static_cast<wchar_t>(0x012D), L'5'});

    // Policy forms with a 128-bit underlying type
    probe<sat_u128>("sat_u128 {U+0431 U+0432 U+0433}", letters);
    probe<sat_i128>("sat_i128 {U+0431 U+0432 U+0433}", letters);

    // U+0434 U+0430: low bytes '4' '0'
    probe<u128>("u128 {U+0434 U+0430}", std::wstring {static_cast<wchar_t>(0x0434), static_cast<wchar_t>(0x0430)});

    // A code point above the BMP on a 32-bit wchar_t: low byte '1'
    if (sizeof(wchar_t) >= 4)
    {
        probe<u128>("u128 {U+10031}", std::wstring {static_cast<wchar_t>(0x10031)});
    }

    // U+0661 in hex mode: low byte 'a'
    probe<u128>("u128 hex {U+0661}", std::wstring {static_cast<wchar_t>(0x0661)}, true);

    return 0;
}
