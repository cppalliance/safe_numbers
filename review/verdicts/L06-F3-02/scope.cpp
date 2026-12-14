// L06-F3-02 scope probe: which basis and floating target pairs are constant expressions for the
// in-range value 5. Build with -DSCOPE_BASIS=8|16|32|64|128 and -DMIN_TARGET=<type>.
// -DSCOPE_SCALAR converts the scalar i64 instead (D-04, not part of the finding).

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <type_traits>

using boost::safe_numbers::bounded_int;
using boost::int128::int128;

#if defined(SCOPE_SCALAR)
constexpr auto converted {static_cast<MIN_TARGET>(boost::safe_numbers::i64 {std::int64_t {5}})};
#elif SCOPE_BASIS == 8
using b = bounded_int<-100, 100>;
static_assert(std::is_same_v<b::basis_type, boost::safe_numbers::i8>);
constexpr auto converted {static_cast<MIN_TARGET>(b {std::int8_t {5}})};
#elif SCOPE_BASIS == 16
using b = bounded_int<-1000, 1000>;
static_assert(std::is_same_v<b::basis_type, boost::safe_numbers::i16>);
constexpr auto converted {static_cast<MIN_TARGET>(b {std::int16_t {5}})};
#elif SCOPE_BASIS == 32
using b = bounded_int<-100000, 100000>;
static_assert(std::is_same_v<b::basis_type, boost::safe_numbers::i32>);
constexpr auto converted {static_cast<MIN_TARGET>(b {std::int32_t {5}})};
#elif SCOPE_BASIS == 64
using b = bounded_int<-5000000000LL, 5000000000LL>;
static_assert(std::is_same_v<b::basis_type, boost::safe_numbers::i64>);
constexpr auto converted {static_cast<MIN_TARGET>(b {std::int64_t {5}})};
#elif SCOPE_BASIS == 128
using b = bounded_int<-(int128 {1} << 100), int128 {1} << 100>;
static_assert(std::is_same_v<b::basis_type, boost::safe_numbers::i128>);
constexpr auto converted {static_cast<MIN_TARGET>(b {int128 {5}})};
#endif

static_assert(converted == 5);

int main()
{
    return 0;
}
