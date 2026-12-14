// L10-F4-04, validator's minimization. No harness header is used.
// MIN_MODE 0: control, no macros.
// MIN_MODE 1: the two macros are the first thing in the TU, as with <windows.h> included first,
//             then only <boost/safe_numbers.hpp>.
// MIN_MODE 2: every external header the library names is read first, then the macros, then the
//             library, so that only the library's own headers are read with the macros defined.
// MIN_MODE 3: control, the macros first, then the same external headers, and no library header.
// The external header list was taken from the #include lines of the library headers.

#ifndef MIN_MODE
#  error "define MIN_MODE to 0, 1, 2 or 3"
#endif

#if MIN_MODE == 1 || MIN_MODE == 3
// minwindef.h, when NOMINMAX is not defined
#define max(a, b) (((a) > (b)) ? (a) : (b))
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif

#if MIN_MODE == 2 || MIN_MODE == 3
#include <array>
#include <bit>
#include <cmath>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <format>
#include <functional>
#include <iostream>
#include <limits>
#include <numeric>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <boost/throw_exception.hpp>
#include <boost/core/bit.hpp>
#include <boost/int128/int128.hpp>
#include <boost/int128/bit.hpp>
#include <boost/int128/string.hpp>
#include <boost/int128/numeric.hpp>
#include <boost/int128/literals.hpp>
#include <boost/int128/iostream.hpp>
#include <boost/int128/hash.hpp>
#include <boost/int128/format.hpp>
#include <boost/int128/charconv.hpp>
#include <boost/charconv.hpp>
#endif

#if MIN_MODE == 2
// minwindef.h, when NOMINMAX is not defined
#define max(a, b) (((a) > (b)) ? (a) : (b))
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif

#if MIN_MODE != 3
#include <boost/safe_numbers.hpp>
#endif

#include <cstdint>
#include <cstdio>

int main()
{
#if MIN_MODE != 3
    using namespace boost::safe_numbers;
    const auto sum {u8 {std::uint8_t {200}} + u8 {std::uint8_t {55}}};
    if (static_cast<std::uint8_t>(sum) != std::uint8_t {255})
    {
        std::puts("unexpected: u8 200 + 55 is not 255");
        return 3;
    }
#else
    const boost::int128::uint128 x {5U};
    if (x != boost::int128::uint128 {5U})
    {
        std::puts("unexpected: uint128 5 is not 5");
        return 3;
    }
#endif
    std::puts("ok");
    return 0;
}
