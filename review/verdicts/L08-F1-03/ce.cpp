// L08-F1-03, constant evaluation check.
//
// The range holds exactly 200 elements. With -DSIZE_TYPE=std::size_t the load is a constant
// expression and lane 200 is 0. With -DSIZE_TYPE=std::uint8_t the build is expected to fail if
// partial_load reads past element 199, because constant evaluation rejects that read.

#include <boost/safe_numbers/simd.hpp>

#include <array>
#include <cstddef>
#include <cstdint>

#ifndef SIZE_TYPE
#  define SIZE_TYPE std::uint8_t
#endif

namespace simd = boost::safe_numbers::simd;
using boost::safe_numbers::u8;

struct fixed_range
{
    std::array<u8, 200U> storage {};

    constexpr auto data() const noexcept -> const u8* { return storage.data(); }
    constexpr auto size() const noexcept -> SIZE_TYPE { return SIZE_TYPE{200}; }
};

constexpr auto lane_200() -> unsigned
{
    const fixed_range r {};
    const auto v {simd::partial_load<simd::vec<u8, 256>>(r)};
    return static_cast<unsigned>(static_cast<std::uint8_t>(v[200]));
}

static_assert(lane_200() == 0U);

int main()
{
    return 0;
}
