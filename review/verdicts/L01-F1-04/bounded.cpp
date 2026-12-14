// Validator check for L01-F1-04: the bounded types share the wrapper, so they fail the same way.

#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <cstdint>
#include <system_error>

using namespace boost::safe_numbers;

template <class T>
constexpr auto len2(const T value) -> int
{
    char buf[16] {};
    const auto r {boost::charconv::to_chars(buf, buf + 16, value, 2)};
    return r.ec == std::errc {} ? static_cast<int>(r.ptr - buf) : -1;
}

static_assert(len2(bounded_uint<0U, 255U> {std::uint8_t {100}}) == 7);

#ifndef CONTROL_ONLY
static_assert(len2(bounded_uint<0U, 255U> {std::uint8_t {200}}) == 8);
#endif

int main()
{
    return 0;
}
