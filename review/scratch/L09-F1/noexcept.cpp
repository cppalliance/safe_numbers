// noexcept and return-type facts for the lane's functions (docs synopses, C.POLICY.NOEXCEPT.1, C.HANDLER.NOEXCEPT.1)
#include <boost/safe_numbers.hpp>
#include "oracle/recording_handler.hpp"
#include <cstdio>
#include <optional>
#include <type_traits>
#include <utility>

using namespace boost::safe_numbers;

#define SHOW(expr) std::printf("%-78s %s\n", #expr, (expr) ? "true" : "false")

int main()
{
    using h8 = basic_u8<sn::recording_handler>;
    using t8 = basic_u8<sn::recording_throw_handler>;
    const u8 a {1U};
    const sat_u8 s {1U};
    const strict_u8 x {1U};
    const h8 h {1U};
    const t8 t {1U};
    const i8 si {1};

    SHOW(noexcept(a << a));
    SHOW(noexcept(a >> a));
    SHOW(noexcept(s << s));
    SHOW(noexcept(s >> s));
    SHOW(noexcept(x << x));
    SHOW(noexcept(h << h));
    SHOW(noexcept(t << t));
    SHOW(noexcept(t >> t));
    SHOW(noexcept(saturating_shl(a, a)));
    SHOW(noexcept(overflowing_shl(a, a)));
    SHOW(noexcept(checked_shl(a, a)));
    SHOW(noexcept(strict_shl(a, a)));
    SHOW(noexcept(saturating_shr(t, t)));
    SHOW(noexcept(checked_shr(t, t)));
    SHOW(noexcept(strict_shr(t, t)));
    SHOW(noexcept(shl<overflow_policy::throw_exception>(s, s)));
    SHOW(noexcept(shl<overflow_policy::saturate>(a, a)));
    SHOW(noexcept(shl<overflow_policy::checked>(a, a)));
    SHOW(noexcept(shl<overflow_policy::overflow_tuple>(a, a)));
    SHOW(noexcept(shl<overflow_policy::strict>(a, a)));
    SHOW(noexcept(shr<overflow_policy::saturate>(t, t)));
    SHOW((std::is_same_v<decltype(overflowing_shl(s, s)), std::pair<sat_u8, bool>>));
    SHOW((std::is_same_v<decltype(checked_shr(h, h)), std::optional<h8>>));
    SHOW((std::is_same_v<decltype(saturating_shl(x, x)), strict_u8>));
    SHOW((std::is_same_v<decltype(shl<overflow_policy::checked>(s, s)), std::optional<sat_u8>>));
    SHOW(noexcept(isqrt(a)));
    SHOW(noexcept(remove_trailing_zeros(a)));
    SHOW(noexcept(is_power_10(a)));
    SHOW(noexcept(is_power_2(a)));
    SHOW(noexcept(ilog2(a)));
    SHOW(noexcept(ilog10(a)));
    SHOW(noexcept(ilog(a, a)));
    SHOW(noexcept(ipow(a, a)));
    SHOW(noexcept(ipow(s, s)));
    SHOW(noexcept(ipow(h, h)));
    SHOW(noexcept(abs_diff(a, a)));
    SHOW(noexcept(abs_diff(si, si)));
    SHOW(noexcept(div_ceil(a, a)));
    SHOW(noexcept(next_multiple_of(a, a)));
    SHOW(noexcept(gcd(a, a)));
    SHOW(noexcept(lcm(a, a)));
    SHOW(noexcept(midpoint(si, si)));
    SHOW(noexcept(rotl(a, 1)));
    SHOW(noexcept(bit_ceil(a)));
    SHOW(noexcept(byteswap(si)));
    SHOW(noexcept(bitswap(a)));
    SHOW((std::is_same_v<decltype(remove_trailing_zeros(u32 {1U}).trimmed_number), std::uint32_t>));
    SHOW((std::is_same_v<decltype(isqrt(s)), sat_u8>));
    SHOW((std::is_same_v<decltype(bit_floor(h)), h8>));
    SHOW((std::is_same_v<decltype(ilog2(a)), int>));
    return 0;
}
