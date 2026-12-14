// Validator side check for L01-F2-01: the same calls in constant evaluation.
// Built twice: without -DBAD it must compile; with -DBAD=1 or -DBAD=2 a compile error
// shows that the failing parse is not a constant expression.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdint>
#include <system_error>

using namespace boost::safe_numbers;

// Returns the error code of a from_chars call on a bounded target with prior value 12
template <typename T>
constexpr auto parse_code(const char* first, const char* last) -> std::errc
{
    T v {std::uint8_t {12}};
    const auto r {boost::charconv::from_chars(first, last, v)};
    return r.ec;
}

constexpr char in_range[] {"15"};
constexpr char above[] {"25"};
constexpr char invalid[] {"abc"};

// Control: a successful parse is a constant expression
static_assert(parse_code<bounded_uint<0U, 20U>>(in_range, in_range + 2) == std::errc {});

#if defined(BAD) && BAD == 1
static_assert(parse_code<bounded_uint<0U, 20U>>(above, above + 2) == std::errc::result_out_of_range);
#elif defined(BAD) && BAD == 2
static_assert(parse_code<bounded_uint<10U, 20U>>(invalid, invalid + 3) == std::errc::invalid_argument);
#endif

int main()
{
    return 0;
}
