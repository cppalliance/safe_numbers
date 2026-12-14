// Probe: the library after <windows.h> without NOMINMAX (simulated: function-like min/max macros)
#include <algorithm>
#include <array>
#include <bit>
#include <charconv>
#include <cmath>
#include <compare>
#include <concepts>
#include <cstdint>
#include <cstdlib>
#include <format>
#include <functional>
#include <iostream>
#include <limits>
#include <numeric>
#include <optional>
#include <random>
#include <span>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
// Boost dependencies come first too, so only the safe_numbers headers see the macros
#include <boost/int128.hpp>
#include <boost/int128/charconv.hpp>
#include <boost/int128/iostream.hpp>
#include <boost/int128/format.hpp>
#include <boost/int128/hash.hpp>
#include <boost/int128/numeric.hpp>
#include <boost/int128/bit.hpp>
#include <boost/int128/literals.hpp>
#include <boost/charconv.hpp>
#include <boost/core/bit.hpp>
#include <boost/throw_exception.hpp>
#include <boost/assert.hpp>
#if CASE == 1
#define min(a, b) (((a) < (b)) ? (a) : (b))
#define max(a, b) (((a) > (b)) ? (a) : (b))
#endif
#include <boost/safe_numbers.hpp>

int main()
{
    using namespace boost::safe_numbers;
    const auto x {u8 {std::uint8_t {1}} + u8 {std::uint8_t {2}}};
    return static_cast<std::uint8_t>(x) == 3 ? 0 : 1;
}
