// HX-02 scope probe (not the minimized reproducer): failed parses into other integer widths,
// signed types, policy forms and 128-bit types, plus one constant-evaluated case.
// Prints one line per case; exit 1 if any target changed.

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdio>
#include <cstring>
#include <system_error>

using namespace boost::safe_numbers;

// Parses failing text into a copy of sentinel and reports whether the copy still equals it.
template <class T>
int probe(const char* name, const char* text, const std::errc want_ec, const T sentinel)
{
    auto value {sentinel};
    const auto r {boost::charconv::from_chars(text, text + std::strlen(text), value)};
    if (r.ec != want_ec)
    {
        std::printf("SETUP: %s \"%s\": unexpected ec\n", name, text);
        return 2;
    }

    const auto kept {value == sentinel};
    const auto zero {value == T {}};
    std::printf("%s: %-8s \"%s\" -> %s\n", kept ? "ok" : "CHANGED", name, text,
                kept ? "unmodified" : (zero ? "now 0" : "now some other value"));
    return kept ? 0 : 1;
}

// Same property in constant evaluation: true when the failed parse kept the sentinel.
constexpr auto constexpr_kept() -> bool
{
    const char text[] {"256"};
    auto value {u8 {7}};
    const auto r {boost::charconv::from_chars(text, text + 3, value)};
    return r.ec == std::errc::result_out_of_range && value == u8 {7};
}

int main()
{
    const auto inv {std::errc::invalid_argument};
    const auto oor {std::errc::result_out_of_range};
    const char* const huge {"999999999999999999999999999999999999999999"};

    auto bad {0};
    bad |= probe("u16", "xyz", inv, u16 {7});
    bad |= probe("u16", "65536", oor, u16 {7});
    bad |= probe("u64", "", inv, u64 {7});
    bad |= probe("u64", "18446744073709551616", oor, u64 {7});
    bad |= probe("u128", "xyz", inv, u128 {7U});
    bad |= probe("u128", huge, oor, u128 {7U});
    bad |= probe("i8", "+5", inv, i8 {-7});
    bad |= probe("i8", "-129", oor, i8 {-7});
    bad |= probe("i64", "9223372036854775808", oor, i64 {-7});
    bad |= probe("i128", "xyz", inv, i128 {-7});
    bad |= probe("i128", huge, oor, i128 {-7});
    bad |= probe("sat_u8", "256", oor, sat_u8 {7});
    bad |= probe("sat_i32", "xyz", inv, sat_i32 {-7});

    static constexpr auto ct_kept {constexpr_kept()};
    std::printf("%s: u8 \"256\" in constant evaluation\n", ct_kept ? "ok" : "CHANGED");
    bad |= ct_kept ? 0 : 1;

    return bad;
}
