// L01-F2-06: stream extraction into i128 and u128 rejects a number with a leading '+'.
// An i128 written with std::showpos does not read back (C.IO.IN.1); the 8 to 64 bit types do.
// Exit 0: contract holds; 1: a valid number set the fail bit.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdio>
#include <cstdint>
#include <ios>
#include <limits>
#include <sstream>
#include <string>

using namespace boost::safe_numbers;

namespace {

int violations {0};

// Write v with std::showpos, read the text back into the same type
template <typename T>
void round_trip(const char* tname, const T v, const T other, const bool counted)
{
    std::ostringstream os;
    os << std::showpos << v;
    const std::string text {os.str()};

    std::istringstream is {text};
    T back {other};
    is >> back;

    if (!is.fail() && back == v)
    {
        std::printf("%s %s: wrote \"%s\" with showpos, read it back\n", counted ? "ok:       " : "control:  ", tname, text.c_str());
        return;
    }

    if (counted)
    {
        ++violations;
    }

    std::printf("%s %s: wrote \"%s\" with showpos, reading it back %s\n", counted ? "VIOLATION:" : "control:  ", tname, text.c_str(),
                is.fail() ? "sets the fail bit" : "gives another value");
}

// Read text into T; expected is the number the text denotes
template <typename T>
void direct(const char* tname, const char* text, const T expected, const T other, const bool counted, const bool hex = false)
{
    std::istringstream is {text};
    if (hex)
    {
        is >> std::hex;
    }

    T v {other};
    is >> v;

    if (!is.fail() && v == expected)
    {
        std::printf("%s %s >> \"%s\"%s: stored the number\n", counted ? "ok:       " : "control:  ", tname, text, hex ? " (hex)" : "");
        return;
    }

    if (counted)
    {
        ++violations;
    }

    std::printf("%s %s >> \"%s\"%s: %s\n", counted ? "VIOLATION:" : "control:  ", tname, text, hex ? " (hex)" : "",
                is.fail() ? "fail bit set" : "another value stored");
}

} // namespace

int main()
{
    using boost::int128::int128;
    using boost::int128::uint128;

    const i128 s5 {int128 {5}};
    const i128 s0 {int128 {0}};
    const i128 s9 {int128 {9}};
    const i128 big {int128 {1, 0U}};                                // 2^64
    const i128 smax {(std::numeric_limits<int128>::max)()};
    const i128 sneg {int128 {-5}};
    const u128 u5 {uint128 {0U, 5U}};
    const u128 u9 {uint128 {0U, 9U}};

    // Controls: the narrower types, and i128 where no '+' is written
    round_trip("i8", i8 {std::int8_t {5}}, i8 {std::int8_t {9}}, false);
    round_trip("i32", i32 {5}, i32 {9}, false);
    round_trip("i64", i64 {std::int64_t {5}}, i64 {std::int64_t {9}}, false);
    round_trip("i64", i64 {std::numeric_limits<std::int64_t>::max()}, i64 {std::int64_t {9}}, false);
    round_trip("i128 (negative)", sneg, s9, false);
    direct("i64", "+5", i64 {std::int64_t {5}}, i64 {std::int64_t {9}}, false);
    direct("u64", "+5", u64 {std::uint64_t {5}}, u64 {std::uint64_t {9}}, false);
    direct("u8", "+5", u8 {std::uint8_t {5}}, u8 {std::uint8_t {9}}, false);
    direct("i128", "5", s5, s9, false);
    direct("u128", "5", u5, u9, false);

    // C.IO.IN.1 round trip
    round_trip("i128", s5, s9, true);
    round_trip("i128", s0, s9, true);
    round_trip("i128", big, s9, true);
    round_trip("i128", smax, s9, true);

    // The same text read directly
    direct("i128", "+5", s5, s9, true);
    direct("i128", " +5", s5, s9, true);
    direct("i128", "+1a", i128 {int128 {26}}, s9, true, true);
    direct("u128", "+5", u5, u9, true);

    if (violations != 0)
    {
        std::printf("%d violation(s) of C.IO.IN.1\n", violations);
        return 1;
    }

    std::printf("contract holds\n");
    return 0;
}
