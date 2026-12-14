#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
using namespace boost::safe_numbers;
int main()
{
    const u32 a {sn::opaque(10U)};
    const u32 b {sn::opaque(3U)};
    const i32 c {sn::opaque(-7)};
    const i32 d {sn::opaque(2)};
    const u8 e {sn::opaque(static_cast<std::uint8_t>(3))};
    const auto r1 {a + b - b * b / b % b};
    const auto r2 {(a << b) >> b};
    const auto r3 {c + d - c * d / d % d};
    const auto r4 {div_ceil(a, b) + next_multiple_of(a, b) + abs_diff(a, b)};
    const auto r5 {e + e - e * e / e % e};
    const auto r6 {saturating_add(a, b) + checked_div(a, b).value() + overflowing_mul(a, b).first + strict_sub(a, b)};
    return (r1 == r2 && r3 == c && r4 == a && r5 == e && r6 == a) ? 1 : 0;
}
