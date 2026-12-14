// H13: two translation units that include every public header must link (no duplicate symbols)
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>
#include <boost/safe_numbers/bounded_floats.hpp>
#include <boost/safe_numbers/limits.hpp>
#include <boost/safe_numbers/iostream.hpp>
#include <boost/safe_numbers/charconv.hpp>
#include <boost/safe_numbers/format.hpp>
#include <boost/safe_numbers/functional.hpp>
#include <boost/safe_numbers/random.hpp>
#include <boost/safe_numbers/bit.hpp>
#include <boost/safe_numbers/byte_conversions.hpp>
#include <boost/safe_numbers/integer_utilities.hpp>
#include <boost/safe_numbers/numeric.hpp>
#include <boost/safe_numbers/cmath.hpp>
#include <boost/safe_numbers/literals.hpp>
#include <boost/safe_numbers/simd.hpp>
#include <sstream>
#include <random>

using namespace boost::safe_numbers;

#ifdef SN_TU_B
auto tu_b(bounded_uint<0U, 100U> x) -> unsigned
#else
auto tu_b(bounded_uint<0U, 100U> x) -> unsigned;
auto tu_a(bounded_uint<0U, 100U> x) -> unsigned
#endif
{
    using namespace boost::safe_numbers::literals;
    std::ostringstream os;
    os << x << ' ' << bounded_int<-5, 5> {static_cast<std::int8_t>(-3)} << ' ' << bounded_float<0.0, 1.0> {0.5};
    char buf[64] {};
    const auto r {boost::charconv::to_chars(buf, buf + sizeof(buf), x)};
    auto y {x};
    static_cast<void>(boost::charconv::from_chars(buf, r.ptr, y));
    std::mt19937_64 rng {42};
    boost::random::uniform_int_distribution<bounded_uint<0U, 100U>> dist;
    const auto d {dist(rng)};
    const auto h {std::hash<bounded_uint<0U, 100U>> {}(d)};
    const auto f {std::format("{} {}", x, 5_u32)};
    const auto m {(std::numeric_limits<bounded_uint<0U, 100U>>::max)()};
    const auto w {bit_width(x) + popcount(x) + static_cast<int>(static_cast<std::uint32_t>(isqrt(u32 {49U}))) + static_cast<int>(static_cast<std::uint32_t>(gcd(u32 {12U}, u32 {18U})))};
    const auto s {static_cast<double>(sqrt(f64 {4.0}))};
    const auto be {to_be(u32 {1U})};
    static_cast<void>(be);
    return static_cast<unsigned>(os.str().size() + f.size() + (h % 3U) + static_cast<std::uint8_t>(y) + static_cast<std::uint8_t>(m) + static_cast<unsigned>(w) + static_cast<unsigned>(s));
}

#ifndef SN_TU_B
int main()
{
    const bounded_uint<0U, 100U> x {static_cast<std::uint8_t>(42)};
    std::printf("%u %u\n", tu_a(x), tu_b(x));
    return 0;
}
#endif
