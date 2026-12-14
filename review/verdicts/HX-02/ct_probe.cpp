// HX-02 constant-evaluation probe (not the minimized reproducer): a failed parse of "256" into u8{7}
// during constant evaluation reports the right ec and ptr and leaves 0, not 7.
// The TU compiles exactly when that observation holds.

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdint>
#include <system_error>

using boost::safe_numbers::u8;

struct outcome
{
    std::errc ec;
    unsigned value;
    int consumed;
};

// Parses "256" into a u8 preset to 7 and returns the error code, the value left and ptr - first.
constexpr auto parse() -> outcome
{
    const char text[] {"256"};
    auto value {u8 {7}};
    const auto r {boost::charconv::from_chars(text, text + 3, value)};
    return {r.ec, static_cast<unsigned>(static_cast<std::uint8_t>(value)), static_cast<int>(r.ptr - text)};
}

static_assert(parse().ec == std::errc::result_out_of_range, "ec matches std::from_chars");
static_assert(parse().consumed == 3, "ptr matches std::from_chars");
static_assert(parse().value == 0U, "observed: the target is 0 after the failed parse");
static_assert(parse().value != 7U, "observed: the target is not the value it had before the call");

int main()
{
    return 0;
}
