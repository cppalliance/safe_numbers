// H15: SIMD converting constructor across policies, reference_wrapper operands and standard
// algorithms in constant evaluation vs runtime.
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/simd.hpp>
#include "oracle/opaque.hpp"
#include "oracle/constexpr_probe.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <functional>
#include <numeric>
#include <stdexcept>

using namespace boost::safe_numbers;

struct fb_handler
{
    template <typename U>
    constexpr auto on_error(const error_kind, const U value, const char*) const noexcept -> U { return value; }
};

template <typename To, typename From>
constexpr auto conv(const std::array<typename From::basis_type, 4>& lanes) -> std::array<typename To::basis_type, 4>
{
    const simd::vec<From, 4> v {lanes};
    const simd::vec<To, 4> r {v};
    return static_cast<std::array<typename To::basis_type, 4>>(r);
}

// policy conversions at one width, and width plus policy at once
static_assert(conv<sat_u8, u8>({0, 1, 254, 255}) == std::array<std::uint8_t, 4> {0, 1, 254, 255});
static_assert(conv<u8, sat_u8>({0, 1, 254, 255}) == std::array<std::uint8_t, 4> {0, 1, 254, 255});
static_assert(conv<basic_u8<fb_handler>, u8>({0, 1, 254, 255}) == std::array<std::uint8_t, 4> {0, 1, 254, 255});
static_assert(conv<u8, basic_u8<fb_handler>>({0, 1, 254, 255}) == std::array<std::uint8_t, 4> {0, 1, 254, 255});
static_assert(conv<sat_i32, i32>({INT32_MIN, -1, 0, INT32_MAX}) == std::array<std::int32_t, 4> {INT32_MIN, -1, 0, INT32_MAX});
static_assert(conv<sat_u8, u16>({0, 1, 254, 255}) == std::array<std::uint8_t, 4> {0, 1, 254, 255});
static_assert(conv<basic_u16<fb_handler>, sat_u64>({0, 1, 65534, 65535}) == std::array<std::uint16_t, 4> {0, 1, 65534, 65535});
static_assert(conv<sat_i8, i64>({-128, -1, 0, 127}) == std::array<std::int8_t, 4> {-128, -1, 0, 127});
static_assert(conv<u64, sat_u8>({0, 1, 254, 255}) == std::array<std::uint64_t, 4> {0, 1, 254, 255});
static_assert(conv<strict_u32, u8>({0, 1, 254, 255}) == std::array<std::uint32_t, 4> {0, 1, 254, 255});
// a lane out of range is an error whatever the policy
static_assert(!SN_IS_CONSTANT(conv<sat_u8, u16>({0, 1, 254, 256})));
static_assert(!SN_IS_CONSTANT(conv<basic_u8<fb_handler>, basic_u16<fb_handler>>({256, 1, 2, 3})));
static_assert(!SN_IS_CONSTANT(conv<sat_i8, sat_i16>({0, 1, 2, -129})));
static_assert(!SN_IS_CONSTANT(conv<sat_i8, i64>({0, 128, 2, 3})));

// reference_wrapper operands
constexpr u8 ca {200};
constexpr u8 cb {55};
constexpr u8 cc {56};
static_assert(std::cref(ca) + std::cref(cb) == u8 {255});
static_assert(ca + std::cref(cb) == u8 {255} && std::cref(ca) - cb == u8 {145} && (std::cref(ca) <=> std::cref(cb)) > 0);
static_assert(!SN_IS_CONSTANT(std::cref(ca) + std::cref(cc)));
constexpr bounded_uint<0U, 100U> bx {60U};
constexpr bounded_uint<0U, 100U> by {40U};
constexpr bounded_uint<0U, 100U> bz {41U};
static_assert(static_cast<std::uint8_t>(std::cref(bx) + std::cref(by)) == 100);
static_assert(!SN_IS_CONSTANT(std::cref(bx) + std::cref(bz)));
constexpr f64 fa {1.5};
constexpr f64 fb {2.25};
static_assert(static_cast<double>(std::cref(fa) * std::cref(fb)) == 3.375);

// standard algorithms
constexpr auto sorted {[]
{
    std::array<i32, 6> a {i32 {5}, i32 {-3}, i32 {INT32_MAX}, i32 {INT32_MIN}, i32 {0}, i32 {7}};
    std::sort(a.begin(), a.end());
    return a;
}()};
static_assert(sorted[0] == i32 {INT32_MIN} && sorted[5] == i32 {INT32_MAX});
constexpr std::array<u8, 4> small {u8 {10}, u8 {20}, u8 {30}, u8 {40}};
constexpr std::array<u8, 4> big {u8 {100}, u8 {100}, u8 {50}, u8 {6}};
static_assert(std::accumulate(small.begin(), small.end(), u8 {0}) == u8 {100});
static_assert(!SN_IS_CONSTANT(std::accumulate(big.begin(), big.end(), u8 {0})));
static_assert(std::accumulate(big.begin(), big.end(), sat_u8 {0}, [](const sat_u8 acc, const u8 x) { return acc + sat_u8 {static_cast<std::uint8_t>(x)}; }) == sat_u8 {255});
static_assert(std::min(u8 {3}, u8 {4}) == u8 {3} && std::max(i64 {-3}, i64 {4}) == i64 {4} && std::clamp(u16 {700}, u16 {1}, u16 {500}) == u16 {500});
static_assert(std::inner_product(small.begin(), small.end(), small.begin(), u16 {0}, std::plus<> {}, [](const u8 x, const u8 y) { return widening_mul(x, y); }) == u16 {3000});

int main()
{
    int bad {};
    // runtime counterparts of the conversion errors: std::domain_error whatever the policy
    try { static_cast<void>(conv<sat_u8, u16>(sn::opaque(std::array<std::uint16_t, 4> {0, 1, 254, 256}))); ++bad; std::printf("MISMATCH no throw 1\n"); }
    catch (const std::domain_error&) {}
    try { static_cast<void>(conv<basic_u8<fb_handler>, basic_u16<fb_handler>>(sn::opaque(std::array<std::uint16_t, 4> {256, 1, 2, 3}))); ++bad; std::printf("MISMATCH no throw 2\n"); }
    catch (const std::domain_error&) {}
    try { static_cast<void>(conv<sat_i8, sat_i16>(sn::opaque(std::array<std::int16_t, 4> {0, 1, 2, -129}))); ++bad; std::printf("MISMATCH no throw 3\n"); }
    catch (const std::domain_error&) {}
    if (conv<sat_u8, u16>(sn::opaque(std::array<std::uint16_t, 4> {0, 1, 254, 255})) != std::array<std::uint8_t, 4> {0, 1, 254, 255}) { ++bad; std::printf("MISMATCH value\n"); }
    try { const std::array<u8, 4> rb {sn::opaque(big)}; static_cast<void>(std::accumulate(rb.begin(), rb.end(), u8 {0})); ++bad; std::printf("MISMATCH no throw 4\n"); }
    catch (const std::overflow_error&) {}
    std::printf("mismatches %d\n", bad);
    return bad != 0 ? 1 : 0;
}
