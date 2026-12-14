// Byte conversions against a cpp_int byte-level reference (C.CONV.BYTES.1-3).
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/byte_conversions.hpp>
#include "oracle/adapt.hpp"
#include "oracle/edge_values.hpp"
#include "oracle/opaque.hpp"
#include "oracle/recording_handler.hpp"
#include <array>
#include <bit>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <span>
#include <stdexcept>
#include <vector>

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using so::big;

static long checks {0};
static long violations {0};

void fail(const char* what, const char* tn, const big& v)
{
    ++violations;
    if (violations < 40)
    {
        std::printf("VIOLATION: %s %s{%s}\n", what, tn, v.str().c_str());
    }
}

// Reference: two's complement bytes, most significant first
template <std::size_t N>
std::array<std::byte, N> ref_be(const big& v)
{
    const big u {v < 0 ? big {v + (big {1} << (8 * N))} : v};
    std::array<std::byte, N> a {};
    for (std::size_t i {0}; i < N; ++i)
    {
        a[N - 1 - i] = static_cast<std::byte>(static_cast<unsigned>((u >> (8 * i)) & 0xFF));
    }
    return a;
}

template <std::size_t N>
big ref_value(const std::array<std::byte, N>& be, const bool is_signed)
{
    big u {0};
    for (std::size_t i {0}; i < N; ++i)
    {
        u = (u << 8) + static_cast<unsigned>(be[i]);
    }
    if (is_signed && u >= (big {1} << (8 * N - 1)))
    {
        u -= big {1} << (8 * N);
    }
    return u;
}

template <class T, bool Swap = true>
void run(const char* tn)
{
    constexpr auto t {so::int_type_of<T>()};
    constexpr std::size_t N {sizeof(T)};
    static_assert(N * 8 == static_cast<std::size_t>(t.bits));
    for (const auto& v : sn::edges::int_edges_z(t.bits, t.is_signed))
    {
        const T x {sn::opaque(so::from_z<T>(v))};
        const auto be {ref_be<N>(v)};
        auto le {be};
        for (std::size_t i {0}; i < N / 2; ++i) { std::swap(le[i], le[N - 1 - i]); }

        ++checks;
        constexpr bool is_le {std::endian::native == std::endian::little};
        if constexpr (Swap || !is_le)
        {
        if (to_be_bytes(x) != be) { fail("to_be_bytes", tn, v); }
        if (from_be_bytes<T>(std::span<const std::byte, N> {be}) != x) { fail("from_be_bytes fixed", tn, v); }
        if (from_be_bytes<T>(std::span<const std::byte> {be}) != x) { fail("from_be_bytes dyn", tn, v); }
        }
        if constexpr (Swap || is_le)
        {
        if (to_le_bytes(x) != le) { fail("to_le_bytes", tn, v); }
        if (from_le_bytes<T>(std::span<const std::byte, N> {le}) != x) { fail("from_le_bytes fixed", tn, v); }
        if (from_le_bytes<T>(std::span<const std::byte> {le}) != x) { fail("from_le_bytes dyn", tn, v); }
        }
        if (to_ne_bytes(x) != (std::endian::native == std::endian::little ? le : be)) { fail("to_ne_bytes", tn, v); }
        std::array<std::byte, N> raw {};
        std::memcpy(raw.data(), &x, N);
        if (to_ne_bytes(x) != raw) { fail("to_ne_bytes vs memcpy", tn, v); }

        // fixed extent
        if (from_ne_bytes<T>(std::span<const std::byte, N> {raw}) != x) { fail("from_ne_bytes fixed", tn, v); }
        // dynamic extent, right size
        if (from_ne_bytes<T>(std::span<const std::byte> {raw}) != x) { fail("from_ne_bytes dyn", tn, v); }

        // to_be / to_le / from_be / from_le: value whose native bytes are the be / le bytes
        const big swapped {ref_value<N>(le, t.is_signed)};   // value of byteswap(x)
        const big tobe {std::endian::native == std::endian::little ? swapped : v};
        const big tole {std::endian::native == std::endian::little ? v : swapped};
        if constexpr (Swap)
        {
        if (so::to_z(to_be(x)) != tobe) { fail("to_be", tn, v); }
        if (so::to_z(from_be(x)) != tobe) { fail("from_be", tn, v); }
        if (so::to_z(byteswap(x)) != swapped) { fail("byteswap", tn, v); }
        if (from_be(to_be(x)) != x) { fail("round trip be", tn, v); }
        }
        if constexpr (Swap || is_le)
        {
        if (so::to_z(to_le(x)) != tole) { fail("to_le", tn, v); }
        if (so::to_z(from_le(x)) != tole) { fail("from_le", tn, v); }
        if (from_le(to_le(x)) != x) { fail("round trip le", tn, v); }
        }
        if constexpr (!Swap && !is_le)
        {
        if (so::to_z(to_be(x)) != tobe) { fail("to_be", tn, v); }
        if (so::to_z(from_be(x)) != tobe) { fail("from_be", tn, v); }
        }
    }

    // dynamic extent, wrong sizes: must throw std::domain_error and read nothing out of bounds
    std::vector<std::byte> buf(N + 1, std::byte {0x5A});
    for (const std::size_t n : {std::size_t {0}, N - 1, N + 1})
    {
        for (int which {0}; which < 3; ++which)
        {
            ++checks;
            bool threw {false};
            try
            {
                const std::span<const std::byte> s {buf.data(), n};
                if constexpr (!Swap) { if (which == 0) { continue; } }
                T r {};
                if constexpr (Swap)
                {
                    r = which == 0 ? from_be_bytes<T>(s) : which == 1 ? from_le_bytes<T>(s) : from_ne_bytes<T>(s);
                }
                else
                {
                    r = from_ne_bytes<T>(s);
                }
                static_cast<void>(r);
            }
            catch (const std::domain_error&)
            {
                threw = true;
            }
            if (!threw) { fail("from_X_bytes wrong dynamic size did not throw domain_error", tn, big {n}); }
        }
    }
}

// constant evaluation spot checks
constexpr std::array<std::byte, 4> k4 {std::byte {0x01}, std::byte {0x02}, std::byte {0x03}, std::byte {0x04}};
static_assert(from_be_bytes<u32>(std::span<const std::byte, 4> {k4}) == u32 {0x01020304U});
static_assert(from_le_bytes<u32>(std::span<const std::byte, 4> {k4}) == u32 {0x04030201U});
static_assert(to_be_bytes(u32 {0x01020304U}) == k4);
static_assert(to_be_bytes(i32 {-2}) == std::array<std::byte, 4> {std::byte {0xFF}, std::byte {0xFF}, std::byte {0xFF}, std::byte {0xFE}});
static_assert(to_le_bytes(i16 {-2}) == std::array<std::byte, 2> {std::byte {0xFE}, std::byte {0xFF}});
constexpr auto be128 {to_be_bytes(u128 {boost::int128::uint128 {UINT64_C(0x0102030405060708), UINT64_C(0x090A0B0C0D0E0F10)}})};
static_assert(be128[0] == std::byte {0x01} && be128[7] == std::byte {0x08} && be128[8] == std::byte {0x09} && be128[15] == std::byte {0x10});

int main()
{
    using H = sn::recording_handler;
    run<u8>("u8"); run<u16>("u16"); run<u32>("u32"); run<u64>("u64"); run<u128>("u128");
    run<i8>("i8"); run<i16>("i16"); run<i32>("i32"); run<i64>("i64"); run<i128, false>("i128");
    run<sat_u16>("sat_u16"); run<sat_i32>("sat_i32"); run<sat_u128>("sat_u128"); run<sat_i128, false>("sat_i128");
    run<strict_u64>("strict_u64"); run<strict_i16>("strict_i16");
    run<basic_u32<H>>("basic_u32<H>"); run<basic_i64<H>>("basic_i64<H>"); run<basic_i128<H>, false>("basic_i128<H>");
    std::printf("checks=%ld violations=%ld\n", checks, violations);
    return violations != 0 ? 1 : 0;
}
