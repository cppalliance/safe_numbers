// L03-F4-04 validator: the generic-code form of the harm. Builds for the builtin types and for
// boost::int128::uint128 in every mode. With -DSN_SAFE it also instantiates for a safe type.
#include <boost/safe_numbers.hpp>

#include <cstdint>
#include <limits>

template <typename T>
constexpr bool supports_subnormals() noexcept
{
    return std::numeric_limits<T>::has_denorm == std::denorm_present;
}

static_assert(!supports_subnormals<std::uint8_t>());
static_assert(supports_subnormals<double>());
static_assert(!supports_subnormals<boost::int128::uint128>());
#ifdef SN_SAFE
static_assert(supports_subnormals<boost::safe_numbers::f64>());
static_assert(!supports_subnormals<boost::safe_numbers::u128>());
#endif

int main()
{
    return 0;
}
