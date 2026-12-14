// HX-02: a failed integer from_chars overwrites the output argument with 0 instead of leaving it
// unmodified as std::from_chars does (C.CHARCONV.FROM.3, answered Q-06).

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdio>
#include <cstring>
#include <system_error>

using namespace boost::safe_numbers;

// Parses text into a value preset to sentinel; the parse must fail with want_ec and keep sentinel.
template <class T>
int check(const char* text, const std::errc want_ec, const T sentinel)
{
    auto value {sentinel};
    const auto r {boost::charconv::from_chars(text, text + std::strlen(text), value)};
    const auto before {static_cast<long long>(static_cast<typename T::basis_type>(sentinel))};
    const auto after {static_cast<long long>(static_cast<typename T::basis_type>(value))};
    if (r.ec != want_ec)
    {
        std::printf("unexpected ec for \"%s\"; not the property under test\n", text);
        return 0;
    }
    if (after != before)
    {
        std::printf("VIOLATION: from_chars(\"%s\") failed but changed the output from %lld to %lld\n", text, before,
                    after);
        return 1;
    }
    std::printf("ok: \"%s\" left the output unmodified\n", text);
    return 0;
}

int main()
{
    auto bad {0};
    bad |= check("xyz", std::errc::invalid_argument, u8 {7});
    bad |= check("256", std::errc::result_out_of_range, u8 {7});
    bad |= check("-1", std::errc::invalid_argument, u32 {12345});
    bad |= check("99999999999", std::errc::result_out_of_range, i32 {-7});
    return bad;
}
