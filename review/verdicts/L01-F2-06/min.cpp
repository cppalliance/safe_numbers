// L01-F2-06 minimized by the validator. No harness headers.
// i128 and u128 stream extraction sets the fail bit for a number with a leading '+'.
// Exit 0: every read succeeds; 1: a 128-bit read fails; 2: a builtin or 64-bit control fails.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <cstdint>
#include <cstdio>
#include <ios>
#include <sstream>
#include <string>

using namespace boost::safe_numbers;

namespace {

// Reads text into T; true when the stream is good and the value equals expected
template <typename T>
auto reads_as(const char* text, const T expected, const T sentinel, const bool hex = false) -> bool
{
    std::istringstream is {text};
    if (hex)
    {
        is >> std::hex;
    }

    T v {sentinel};
    is >> v;
    return !is.fail() && v == expected;
}

// Text that operator<< writes for v under std::showpos
template <typename T>
auto showpos_text(const T v) -> std::string
{
    std::ostringstream os;
    os << std::showpos << v;
    return os.str();
}

} // namespace

int main()
{
    using boost::int128::int128;
    using boost::int128::uint128;

    // Controls: builtin extraction and the 64-bit library types accept a leading '+'
    const bool controls_ok {
        reads_as<long long>("+5", 5LL, 9LL) &&
        reads_as<unsigned long long>("+5", 5ULL, 9ULL) &&
        reads_as<long long>("+1a", 26LL, 9LL, true) &&
        reads_as<i64>("+5", i64 {std::int64_t {5}}, i64 {std::int64_t {9}}) &&
        reads_as<u64>("+5", u64 {std::uint64_t {5}}, u64 {std::uint64_t {9}}) &&
        reads_as<i128>("5", i128 {int128 {5}}, i128 {int128 {9}}) &&
        reads_as<u128>("5", u128 {uint128 {0U, 5U}}, u128 {uint128 {0U, 9U}}) &&
        showpos_text(5LL) == "+5" &&
        showpos_text(i64 {std::int64_t {5}}) == "+5" &&
        showpos_text(i128 {int128 {5}}) == "+5" &&
        reads_as<i64>(showpos_text(i64 {std::int64_t {5}}).c_str(), i64 {std::int64_t {5}}, i64 {std::int64_t {9}})
    };

    if (!controls_ok)
    {
        std::printf("SETUP: a control failed\n");
        return 2;
    }

    int bad {0};

    // The library's own showpos output for i128 {5} is "+5" (checked above); read it back
    if (!reads_as<i128>(showpos_text(i128 {int128 {5}}).c_str(), i128 {int128 {5}}, i128 {int128 {9}}))
    {
        std::printf("VIOLATION: i128 {5} written with showpos (\"+5\") does not read back\n");
        ++bad;
    }

    if (!reads_as<i128>("+5", i128 {int128 {5}}, i128 {int128 {9}}))
    {
        std::printf("VIOLATION: i128 >> \"+5\" does not store 5\n");
        ++bad;
    }

    if (!reads_as<i128>("+1a", i128 {int128 {26}}, i128 {int128 {9}}, true))
    {
        std::printf("VIOLATION: i128 >> \"+1a\" (hex) does not store 26\n");
        ++bad;
    }

    if (!reads_as<u128>("+5", u128 {uint128 {0U, 5U}}, u128 {uint128 {0U, 9U}}))
    {
        std::printf("VIOLATION: u128 >> \"+5\" does not store 5\n");
        ++bad;
    }

    // What the failing read leaves behind
    {
        std::istringstream is {"+5"};
        i128 v {int128 {9}};
        is >> v;
        std::printf("detail: i128 >> \"+5\": fail=%d value_is_zero=%d\n",
                    static_cast<int>(is.fail()), static_cast<int>(v == i128 {int128 {0}}));
    }

    if (bad != 0)
    {
        return 1;
    }

    std::printf("all reads succeed\n");
    return 0;
}
