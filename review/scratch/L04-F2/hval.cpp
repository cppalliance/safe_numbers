// H11: handler types, operators L04-F1 did not put in its handler groups (++ -- unary minus,
// shifts): constant evaluation vs runtime, value handed to the handler and the result.
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <limits>

using namespace boost::safe_numbers;
using b128u = boost::int128::uint128;
using b128i = boost::int128::int128;

// Returns fallback ^ (kind + 1), so both the fallback and the kind show in the result
struct mix_handler
{
    template <typename U>
    constexpr auto on_error(const error_kind kind, const U value, const char*) const noexcept -> U
    {
        return static_cast<U>(value ^ static_cast<U>(static_cast<int>(kind) + 1));
    }
};

template <typename T>
struct out_t
{
    std::array<T, 8> r;
    constexpr bool operator==(const out_t&) const = default;
};

template <typename T, bool Signed>
constexpr auto ops(const T a, const T b) -> out_t<T>
{
    auto x1 {a}; ++x1;
    auto x2 {a}; const auto old2 {x2++};
    auto x3 {a}; --x3;
    auto x4 {a}; const auto old4 {x4--};
    out_t<T> o {{x1, old2, x3, old4, x2, x4, a, b}};
    if constexpr (Signed)
    {
        o.r[6] = -a;
        o.r[7] = -b;
    }
    else
    {
        o.r[6] = a << b;
        o.r[7] = a >> b;
    }
    return o;
}

template <typename T, typename B, bool Signed>
int run(const char* name)
{
    static constexpr auto vals {[]
    {
        constexpr B mx {std::numeric_limits<B>::max()};
        constexpr B mn {std::numeric_limits<B>::min()};
        constexpr int d {std::numeric_limits<B>::digits};
        return std::array<B, 14> {B {0}, B {1}, B {2}, mx, static_cast<B>(mx - B {1}), mn, static_cast<B>(mn + B {1}),
                                  static_cast<B>(mx / B {2}), static_cast<B>(mx / B {2} + B {1}), static_cast<B>(d - 1), static_cast<B>(d), static_cast<B>(d + 1),
                                  static_cast<B>(B {1} << (d / 2)), static_cast<B>(B {3})};
    }()};
    static constexpr auto tab {[]
    {
        std::array<out_t<T>, 14 * 14> t {};
        for (std::size_t i {}; i < 14; ++i)
        {
            for (std::size_t j {}; j < 14; ++j)
            {
                t[i * 14 + j] = ops<T, Signed>(T {vals[i]}, T {vals[j]});
            }
        }
        return t;
    }()};
    int bad {};
    for (std::size_t i {}; i < 14; ++i)
    {
        for (std::size_t j {}; j < 14; ++j)
        {
            const auto rt {ops<T, Signed>(T {sn::opaque(vals[i])}, T {sn::opaque(vals[j])})};
            if (!(rt == tab[i * 14 + j]))
            {
                ++bad;
            }
        }
    }
    std::printf("%s: 196 inputs x 8 results, %d mismatching inputs\n", name, bad);
    return bad;
}

int main()
{
    int bad {};
    bad += run<basic_u8<mix_handler>, std::uint8_t, false>("u8");
    bad += run<basic_u16<mix_handler>, std::uint16_t, false>("u16");
    bad += run<basic_u32<mix_handler>, std::uint32_t, false>("u32");
    bad += run<basic_u64<mix_handler>, std::uint64_t, false>("u64");
    bad += run<basic_u128<mix_handler>, b128u, false>("u128");
    bad += run<basic_i8<mix_handler>, std::int8_t, true>("i8");
    bad += run<basic_i16<mix_handler>, std::int16_t, true>("i16");
    bad += run<basic_i32<mix_handler>, std::int32_t, true>("i32");
    bad += run<basic_i64<mix_handler>, std::int64_t, true>("i64");
    bad += run<basic_i128<mix_handler>, b128i, true>("i128");
    return bad != 0 ? 1 : 0;
}
