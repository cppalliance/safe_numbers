// HX-02 minimized: a failed from_chars into u8 must leave the target unmodified (C.CHARCONV.FROM.3).
// Controls: std::from_chars and raw boost::charconv::from_chars into std::uint8_t, same text and sentinel.
// Exit 0: contract holds; 1: contract violated; 2: a control disagrees with the expected values.

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <system_error>

// Runs one failing text through both controls and the wrapper; the target starts at 7 each time.
int run_case(const char* first, const char* last, const std::errc want_ec, const char* want_ptr)
{
    using boost::safe_numbers::u8;

    // Control 1: the oracle the clause names.
    auto std_value {std::uint8_t {7}};
    const auto std_r {std::from_chars(first, last, std_value)};
    if (std_r.ec != want_ec || std_r.ptr != want_ptr || std_value != 7)
    {
        std::printf("SETUP: std::from_chars(\"%s\") disagrees with the expected values\n", first);
        return 2;
    }

    // Control 2: Boost.Charconv on the underlying type, without the wrapper.
    auto raw_value {std::uint8_t {7}};
    const auto raw_r {boost::charconv::from_chars(first, last, raw_value)};
    if (raw_r.ec != want_ec || raw_r.ptr != want_ptr || raw_value != 7)
    {
        std::printf("SETUP: raw boost::charconv::from_chars(\"%s\") left %u\n", first,
                    static_cast<unsigned>(raw_value));
        return 2;
    }

    // Subject: the safe_numbers wrapper.
    auto value {u8 {7}};
    const auto r {boost::charconv::from_chars(first, last, value)};
    if (r.ec != want_ec || r.ptr != want_ptr)
    {
        std::printf("SETUP: wrapper from_chars(\"%s\") returned an unexpected ec or ptr\n", first);
        return 2;
    }

    const auto after {static_cast<unsigned>(static_cast<std::uint8_t>(value))};
    if (after != 7U || !(value == u8 {7}))
    {
        std::printf("VIOLATION: from_chars(\"%s\") into u8{7} failed and left %u; std and raw Boost.Charconv left 7\n",
                    first, after);
        return 1;
    }

    std::printf("ok: from_chars(\"%s\") into u8{7} failed and left 7\n", first);
    return 0;
}

int main()
{
    const char invalid[] {"xyz"};
    const char too_big[] {"256"};

    // "xyz": no match, so ptr == first. "256": all three digits match, so ptr == first + 3.
    const auto a {run_case(invalid, invalid + 3, std::errc::invalid_argument, invalid)};
    const auto b {run_case(too_big, too_big + 3, std::errc::result_out_of_range, too_big + 3)};

    if (a == 2 || b == 2)
    {
        return 2;
    }

    return (a | b) != 0 ? 1 : 0;
}
