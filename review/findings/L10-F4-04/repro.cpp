// L10-F4-04: the library headers do not compile when function-like min and max macros are
// defined, which is what <windows.h> does unless NOMINMAX is set.
// SN_FORM 0: control, no macros. SN_FORM 1: the macros are defined before <boost/safe_numbers.hpp>.
// SN_FORM 2: control, the macros are defined before the headers the library depends on, to show
// that the standard library and the Boost dependencies are not what fails.
// The standard headers and the Boost dependencies are included first, so that in form 1 only
// the safe_numbers headers are read with the macros defined.

#include <algorithm>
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
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

#if SN_FORM == 2
// What <windows.h> (minwindef.h) defines unless NOMINMAX is set
#define max(a, b) (((a) > (b)) ? (a) : (b))
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif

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

#if SN_FORM == 1
// What <windows.h> (minwindef.h) defines unless NOMINMAX is set
#define max(a, b) (((a) > (b)) ? (a) : (b))
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif

#if SN_FORM != 2
#include <boost/safe_numbers.hpp>
#endif

int main()
{
#if SN_FORM != 2
    using namespace boost::safe_numbers;
    const auto sum {u8 {std::uint8_t {1}} + u8 {std::uint8_t {2}}};
    return sum == u8 {std::uint8_t {3}} ? 0 : 3;
#else
    const boost::int128::uint128 x {5U};
    return x == boost::int128::uint128 {5U} ? 0 : 3;
#endif
}
