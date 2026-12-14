#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/byte_conversions.hpp>
#include <array>
#include <cstddef>
#include <span>
using namespace boost::safe_numbers;
using BU = bounded_uint<0U, 100U>;
using BI = bounded_int<-100, 100>;
template <class T> concept has_to_be = requires (T x) { to_be(x); };
template <class T> concept has_to_le = requires (T x) { to_le(x); };
template <class T> concept has_to_be_bytes = requires (T x) { to_be_bytes(x); };
template <class T> concept has_to_ne_bytes = requires (T x) { to_ne_bytes(x); };
template <class T> concept has_from_le_bytes = requires (std::span<const std::byte> s) { from_le_bytes<T>(s); };
template <class T> concept has_byteswap = requires (T x) { byteswap(x); };
static_assert(has_to_be<u32> && has_to_le<u32> && has_to_be_bytes<u32> && has_to_ne_bytes<u32> && has_from_le_bytes<u32> && has_byteswap<u32>);
static_assert(!has_to_be<BU> && !has_to_le<BU> && !has_to_be_bytes<BU> && !has_to_ne_bytes<BU> && !has_from_le_bytes<BU> && !has_byteswap<BU>);
static_assert(!has_to_be<BI> && !has_to_le<BI> && !has_to_be_bytes<BI> && !has_to_ne_bytes<BI> && !has_from_le_bytes<BI> && !has_byteswap<BI>);
static_assert(!has_to_be<f32> && !has_to_le<f64> && !has_to_be_bytes<f32> && !has_to_ne_bytes<f64> && !has_from_le_bytes<f32> && !has_byteswap<f64>);
static_assert(!has_to_be<std::uint32_t> && !has_from_le_bytes<std::uint32_t>);
int main() {}
