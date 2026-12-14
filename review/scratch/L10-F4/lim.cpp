// Probe: numeric_limits and hash
#if CASE == 1
#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/safe_numbers/signed_integers.hpp>
#include <boost/safe_numbers/floats.hpp>
#include <boost/safe_numbers/bounded_integers.hpp>
#include <limits>
#else
#include <boost/safe_numbers.hpp>
#endif
#include <cstdio>
#include <cstdint>
#include <functional>
#include <unordered_set>

using namespace boost::safe_numbers;

struct wh
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T value, const char*) const noexcept -> T { return value; }
};

template <typename T, typename B>
int check_int(const char* name)
{
    using L = std::numeric_limits<T>;
    using R = std::numeric_limits<B>;
    int bad {};
    #define CK(m) if (L::m != R::m) { std::printf("MISMATCH %s::%s\n", name, #m); ++bad; }
    CK(is_specialized) CK(is_signed) CK(is_integer) CK(is_exact) CK(has_infinity) CK(has_quiet_NaN) CK(has_signaling_NaN)
    CK(round_style) CK(is_iec559) CK(is_bounded) CK(is_modulo) CK(digits) CK(digits10) CK(max_digits10) CK(radix)
    CK(min_exponent) CK(min_exponent10) CK(max_exponent) CK(max_exponent10) CK(traps) CK(tinyness_before)
    #undef CK
    if (static_cast<B>(L::min()) != R::min()) { std::printf("MISMATCH %s::min()\n", name); ++bad; }
    if (static_cast<B>(L::max()) != R::max()) { std::printf("MISMATCH %s::max()\n", name); ++bad; }
    if (static_cast<B>(L::lowest()) != R::lowest()) { std::printf("MISMATCH %s::lowest()\n", name); ++bad; }
    if (static_cast<B>(L::epsilon()) != B {}) { std::printf("MISMATCH %s::epsilon()\n", name); ++bad; }
    return bad;
}

int main()
{
#if CASE == 0
    int bad {};
    bad += check_int<u8, std::uint8_t>("u8");
    bad += check_int<u16, std::uint16_t>("u16");
    bad += check_int<u32, std::uint32_t>("u32");
    bad += check_int<u64, std::uint64_t>("u64");
    bad += check_int<u128, boost::int128::uint128>("u128");
    bad += check_int<i8, std::int8_t>("i8");
    bad += check_int<i16, std::int16_t>("i16");
    bad += check_int<i32, std::int32_t>("i32");
    bad += check_int<i64, std::int64_t>("i64");
    bad += check_int<i128, boost::int128::int128>("i128");
    bad += check_int<sat_u8, std::uint8_t>("sat_u8");
    bad += check_int<strict_i32, std::int32_t>("strict_i32");
    bad += check_int<basic_u16<wh>, std::uint16_t>("basic_u16<wh>");
    bad += check_int<basic_i64<wh>, std::int64_t>("basic_i64<wh>");
    bad += check_int<const u8, std::uint8_t>("const u8");
    std::printf("int mismatches: %d\n", bad);
    // noexcept
    std::printf("noexcept min %d max %d lowest %d epsilon %d | builtin %d\n",
                static_cast<int>(noexcept(std::numeric_limits<u8>::min())), static_cast<int>(noexcept(std::numeric_limits<u8>::max())),
                static_cast<int>(noexcept(std::numeric_limits<u8>::lowest())), static_cast<int>(noexcept(std::numeric_limits<u8>::epsilon())),
                static_cast<int>(noexcept(std::numeric_limits<std::uint8_t>::max())));
    std::printf("noexcept f32 max %d inf %d qnan %d | bounded_uint min %d max %d | bounded_float max %d\n",
                static_cast<int>(noexcept(std::numeric_limits<f32>::max())), static_cast<int>(noexcept(std::numeric_limits<f32>::infinity())),
                static_cast<int>(noexcept(std::numeric_limits<f32>::quiet_NaN())),
                static_cast<int>(noexcept(std::numeric_limits<bounded_uint<1U, 5U>>::min())), static_cast<int>(noexcept(std::numeric_limits<bounded_uint<1U, 5U>>::max())),
                static_cast<int>(noexcept(std::numeric_limits<bounded_float<0.0F, 1.0F>>::max())));
    // bounded
    using bu = bounded_uint<3U, 300U>;
    using bi = bounded_int<-3, 300>;
    using bf = bounded_float<-1.5F, 2.5F>;
    std::printf("bu min %u max %u lowest %u eps %u digits %d is_modulo %d is_signed %d\n",
                static_cast<unsigned>(static_cast<std::uint16_t>(std::numeric_limits<bu>::min())), static_cast<unsigned>(static_cast<std::uint16_t>(std::numeric_limits<bu>::max())),
                static_cast<unsigned>(static_cast<std::uint16_t>(std::numeric_limits<bu>::lowest())), static_cast<unsigned>(static_cast<std::uint16_t>(std::numeric_limits<bu>::epsilon())),
                std::numeric_limits<bu>::digits, static_cast<int>(std::numeric_limits<bu>::is_modulo), static_cast<int>(std::numeric_limits<bu>::is_signed));
    std::printf("bi min %d max %d lowest %d digits %d is_signed %d is_integer %d\n",
                static_cast<int>(static_cast<std::int16_t>(std::numeric_limits<bi>::min())), static_cast<int>(static_cast<std::int16_t>(std::numeric_limits<bi>::max())),
                static_cast<int>(static_cast<std::int16_t>(std::numeric_limits<bi>::lowest())), std::numeric_limits<bi>::digits,
                static_cast<int>(std::numeric_limits<bi>::is_signed), static_cast<int>(std::numeric_limits<bi>::is_integer));
    std::printf("bf min %g max %g lowest %g inf %g is_iec559 %d has_inf %d is_bounded %d is_specialized %d\n",
                static_cast<double>(static_cast<float>(std::numeric_limits<bf>::min())), static_cast<double>(static_cast<float>(std::numeric_limits<bf>::max())),
                static_cast<double>(static_cast<float>(std::numeric_limits<bf>::lowest())), static_cast<double>(static_cast<float>(std::numeric_limits<bf>::infinity())),
                static_cast<int>(std::numeric_limits<bf>::is_iec559), static_cast<int>(std::numeric_limits<bf>::has_infinity), static_cast<int>(std::numeric_limits<bf>::is_bounded),
                static_cast<int>(std::numeric_limits<bf>::is_specialized));
    std::printf("cv: const bu is_specialized %d, const f32 %d, volatile i8 %d, const bf %d\n", static_cast<int>(std::numeric_limits<const bu>::is_specialized),
                static_cast<int>(std::numeric_limits<const f32>::is_specialized), static_cast<int>(std::numeric_limits<volatile i8>::is_specialized),
                static_cast<int>(std::numeric_limits<const bf>::is_specialized));
    // hash
    const std::hash<f64> hf;
    const std::hash<bounded_float<-1.0, 1.0>> hbf;
    using bd = bounded_float<-1.0, 1.0>;
    std::printf("hash f64 +0 == -0: %d (equal %d); bounded_float +0 == -0: %d (equal %d)\n", static_cast<int>(hf(f64 {0.0}) == hf(f64 {-0.0})), static_cast<int>(f64 {0.0} == f64 {-0.0}),
                static_cast<int>(hbf(bd {0.0}) == hbf(bd {-0.0})), static_cast<int>(bd {0.0} == bd {-0.0}));
    std::printf("hash u32 == builtin: %d; i128: %d; bu: %d; noexcept %d %d\n", static_cast<int>(std::hash<u32> {}(u32 {42U}) == std::hash<std::uint32_t> {}(42U)),
                static_cast<int>(std::hash<i128> {}(i128 {boost::int128::int128 {-5}}) == std::hash<boost::int128::int128> {}(boost::int128::int128 {-5})),
                static_cast<int>(std::hash<bu> {}(bu {std::uint16_t {42}}) == std::hash<std::uint16_t> {}(std::uint16_t {42})),
                static_cast<int>(noexcept(std::hash<u32> {}(u32 {}))), static_cast<int>(noexcept(std::hash<bd> {}(bd {0.0}))));
    std::unordered_set<sat_u8> s1; s1.insert(sat_u8 {std::uint8_t {1}});
    std::unordered_set<basic_u16<wh>> s2; s2.insert(basic_u16<wh> {std::uint16_t {1}});
    std::unordered_set<strict_i32> s3; s3.insert(strict_i32 {1});
    std::unordered_set<sat_f32> s4; s4.insert(sat_f32 {1.0F});
    std::unordered_set<bi> s5; s5.insert(bi {std::int16_t {1}});
    std::printf("sets ok\n");
#elif CASE == 1
    // limits.hpp not included: what does the primary template say?
    std::printf("no limits.hpp: u32 is_specialized %d max %u ; i32 min %d ; f32 max %g ; bounded max %u\n",
                static_cast<int>(std::numeric_limits<u32>::is_specialized), static_cast<unsigned>(std::numeric_limits<u32>::max()),
                static_cast<int>(std::numeric_limits<i32>::min()), static_cast<double>(static_cast<float>(std::numeric_limits<f32>::max())),
                static_cast<unsigned>(static_cast<std::uint8_t>(u8 {})));
#endif
    return 0;
}
