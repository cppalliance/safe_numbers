// H13: bit, utility and numeric functions on policy forms, constant evaluation vs runtime
// (valid inputs only: results inside the type's range).
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <limits>

using namespace boost::safe_numbers;
using b128u = boost::int128::uint128;

struct fb_handler
{
    template <typename U>
    constexpr auto on_error(const error_kind, const U value, const char*) const noexcept -> U
    {
        return value;
    }
};

template <typename T>
struct out_t
{
    std::array<T, 14> v;
    std::array<int, 9> n;
    constexpr bool operator==(const out_t&) const = default;
};

template <typename T>
constexpr auto calc(const T a, const T b) -> out_t<T>
{
    using B = typename T::basis_type;
    const T one {B {1}};
    const T small {static_cast<B>(static_cast<B>(b) % B {7} + B {1})}; // 1..7
    const T half {static_cast<B>(static_cast<B>(a) >> 1U)};
    out_t<T> o {};
    o.v = {bit_floor(a), bit_ceil(T {static_cast<B>(static_cast<B>(half) >> 1U)}), byteswap(a), bitswap(a), rotl(a, 3), rotr(a, -5),
           midpoint(a, b), gcd(a, b), abs_diff(a, b), isqrt(a), ipow(small, T {B {2}}), div_ceil(half, small),
           next_multiple_of(T {static_cast<B>(static_cast<B>(half) >> 4U)}, small), lcm(small, one)};
    o.n = {has_single_bit(a) ? 1 : 0, bit_width(a), countl_zero(a), countl_one(a), countr_zero(a), countr_one(a), popcount(a),
           static_cast<int>(ilog2(T {static_cast<B>(static_cast<B>(a) | B {1})})), static_cast<int>(ilog10(T {static_cast<B>(static_cast<B>(b) | B {1})}))};
    return o;
}

template <typename T>
int run(const char* name)
{
    using B = typename T::basis_type;
    static constexpr auto vals {[]
    {
        constexpr B mx {std::numeric_limits<B>::max()};
        constexpr int d {std::numeric_limits<B>::digits};
        return std::array<B, 12> {B {0}, B {1}, B {2}, B {3}, mx, static_cast<B>(mx - B {1}), static_cast<B>(mx / B {2}), static_cast<B>(mx / B {2} + B {1}),
                                  static_cast<B>(B {1} << (d / 2)), static_cast<B>(mx / B {3}), static_cast<B>(B {100}), static_cast<B>(mx / B {10})};
    }()};
    static constexpr auto tab {[]
    {
        std::array<out_t<T>, 144> t {};
        for (std::size_t i {}; i < 12; ++i)
        {
            for (std::size_t j {}; j < 12; ++j)
            {
                t[i * 12 + j] = calc(T {vals[i]}, T {vals[j]});
            }
        }
        return t;
    }()};
    int bad {};
    for (std::size_t i {}; i < 12; ++i)
    {
        for (std::size_t j {}; j < 12; ++j)
        {
            const auto rt {calc(T {sn::opaque(vals[i])}, T {sn::opaque(vals[j])})};
            if (!(rt == tab[i * 12 + j]))
            {
                ++bad;
            }
        }
    }
    std::printf("%s: 144 inputs x 23 results, %d mismatching inputs\n", name, bad);
    return bad;
}

int main()
{
    int bad {};
    bad += run<u32>("u32");
    bad += run<sat_u8>("sat_u8");
    bad += run<sat_u32>("sat_u32");
    bad += run<sat_u128>("sat_u128");
    bad += run<strict_u16>("strict_u16");
    bad += run<strict_u64>("strict_u64");
    bad += run<basic_u8<fb_handler>>("handler u8");
    bad += run<basic_u64<fb_handler>>("handler u64");
    bad += run<basic_u128<fb_handler>>("handler u128");
    return bad != 0 ? 1 : 0;
}
