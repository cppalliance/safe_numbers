// H4a: byte conversions in constant evaluation vs runtime vs a byte-level reference.
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include "oracle/constexpr_probe.hpp"
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <span>

using namespace boost::safe_numbers;

template <std::size_t S>
struct out_t
{
    std::array<std::byte, S> be {};
    std::array<std::byte, S> le {};
    std::array<std::byte, S> ne {};
    bool round_be {};
    bool round_le {};
    bool round_ne {};
    bool round_dyn {};
    bool swap_ok {};
    constexpr bool operator==(const out_t&) const = default;
};

template <typename T>
constexpr auto compute(const T x) -> out_t<sizeof(T)>
{
    constexpr std::size_t S {sizeof(T)};
    out_t<S> o {};
    o.be = to_be_bytes(x);
    o.le = to_le_bytes(x);
    o.ne = to_ne_bytes(x);
    o.round_be = from_be_bytes<T>(std::span<const std::byte, S> {o.be}) == x;
    o.round_le = from_le_bytes<T>(std::span<const std::byte, S> {o.le}) == x;
    o.round_ne = from_ne_bytes<T>(std::span<const std::byte, S> {o.ne}) == x;
    o.round_dyn = from_be_bytes<T>(std::span<const std::byte> {o.be}) == x &&
                  from_le_bytes<T>(std::span<const std::byte> {o.le}) == x &&
                  from_ne_bytes<T>(std::span<const std::byte> {o.ne}) == x;
    o.swap_ok = from_be(to_be(x)) == x && from_le(to_le(x)) == x && to_le(x) == x && to_be(x) == byteswap(x);
    return o;
}

// Value k of a type: byte i is a function of (k, i), so every byte differs
template <typename T>
constexpr auto value(const unsigned k) -> T
{
    using U = typename T::basis_type;
    constexpr std::size_t S {sizeof(T)};
    std::array<std::byte, S> b {};
    for (std::size_t i {}; i < S; ++i)
    {
        unsigned v {(k * 37U + static_cast<unsigned>(i) * 101U + 1U) & 0xFFU};
        if (k == 0) { v = 0; }
        if (k == 1) { v = 0xFF; }
        if (k == 2) { v = (i == S - 1) ? 0x80U : 0U; }
        if (k == 3) { v = (i == 0) ? 0x01U : 0U; }
        b[i] = static_cast<std::byte>(v);
    }
    return T {std::bit_cast<U>(b)};
}

constexpr unsigned NK {64};

template <typename T>
int run(const char* name)
{
    constexpr std::size_t S {sizeof(T)};
    static constexpr auto tab {[]
    {
        std::array<out_t<S>, NK> t {};
        for (unsigned k {}; k < NK; ++k)
        {
            t[k] = compute(value<T>(k));
        }
        return t;
    }()};

    int bad {};
    for (unsigned k {}; k < NK; ++k)
    {
        const auto x {sn::opaque(value<T>(k))};
        const auto rt {compute(x)};
        // Reference: little-endian host, so ne == le == object bytes, be reversed
        const auto obj {std::bit_cast<std::array<std::byte, S>>(x)};
        bool ref_ok {rt.le == obj && rt.ne == obj && rt.round_be && rt.round_le && rt.round_ne && rt.round_dyn && rt.swap_ok};
        for (std::size_t i {}; i < S; ++i)
        {
            ref_ok = ref_ok && rt.be[i] == obj[S - 1 - i];
        }
        if (!(tab[k] == rt) || !ref_ok)
        {
            if (++bad <= 3)
            {
                std::printf("MISMATCH %s k=%u constant==runtime %d reference %d\n", name, k, tab[k] == rt ? 1 : 0, ref_ok ? 1 : 0);
            }
        }
    }
    std::printf("%s: %u values, %d mismatches\n", name, NK, bad);
    return bad;
}

// Wrong dynamic size: not a constant expression
static constexpr std::array<std::byte, 16> sixteen {};
static_assert(!SN_IS_CONSTANT(from_be_bytes<u32>(std::span<const std::byte> {sixteen.data(), 3})));
static_assert(!SN_IS_CONSTANT(from_le_bytes<u64>(std::span<const std::byte> {sixteen.data(), 9})));
static_assert(!SN_IS_CONSTANT(from_ne_bytes<u8>(std::span<const std::byte> {sixteen.data(), 0})));
static_assert(SN_IS_CONSTANT(from_be_bytes<u32>(std::span<const std::byte> {sixteen.data(), 4})));
static_assert(SN_IS_CONSTANT(from_ne_bytes<u128>(std::span<const std::byte> {sixteen.data(), 16})));

int main()
{
    int bad {};
    bad += run<u8>("u8");
    bad += run<u16>("u16");
    bad += run<u32>("u32");
    bad += run<u64>("u64");
    bad += run<u128>("u128");
    bad += run<sat_u32>("sat_u32");
    bad += run<strict_u64>("strict_u64");
    bad += run<sat_u128>("sat_u128");
    #ifndef SN_NO_SIGNED
    bad += run<i8>("i8");
    bad += run<i16>("i16");
    bad += run<i32>("i32");
    bad += run<i64>("i64");
    bad += run<sat_i16>("sat_i16");
    #endif
    return bad != 0 ? 1 : 0;
}
