// numeric_limits: member-by-member against the basis type and cpp_int (C.LIMITS.*).
#include <boost/safe_numbers.hpp>
#include <boost/safe_numbers/limits.hpp>
#include "oracle/adapt.hpp"
#include "oracle/recording_handler.hpp"
#include <cstdio>
#include <cstring>
#include <limits>

using namespace boost::safe_numbers;
namespace so = sn::oracle;
using so::big;

static int bad {0};
#define CHECK(c) do { if (!(c)) { ++bad; std::printf("VIOLATION: %s [%s]\n", #c, name); } } while (false)

template <class T>
void ints(const char* name, const int bits, const bool is_signed)
{
    using L = std::numeric_limits<T>;
    using B = std::numeric_limits<typename T::basis_type>;
    const big lo {is_signed ? big {-(big {1} << (bits - 1))} : big {0}};
    const big hi {is_signed ? big {(big {1} << (bits - 1)) - 1} : big {(big {1} << bits) - 1}};
    CHECK(L::is_specialized);
    CHECK(L::is_signed == is_signed);
    CHECK(L::is_integer);
    CHECK(L::is_exact);
    CHECK(L::digits == (is_signed ? bits - 1 : bits));
    CHECK(L::digits10 == B::digits10);
    CHECK(L::is_modulo == B::is_modulo);
    CHECK(L::max_digits10 == B::max_digits10);
    CHECK(L::radix == 2);
    CHECK(L::is_bounded);
    CHECK(so::to_z(L::min()) == lo);
    CHECK(so::to_z(L::lowest()) == lo);
    CHECK(so::to_z(L::max()) == hi);
    CHECK(so::to_z(L::epsilon()) == 0);
    CHECK(so::to_z(L::round_error()) == 0);
    CHECK(so::to_z(L::infinity()) == 0);
    CHECK(so::to_z(L::quiet_NaN()) == 0);
    CHECK(so::to_z(L::signaling_NaN()) == 0);
    CHECK(so::to_z(L::denorm_min()) == 0);
    // digits10: largest d with 10^d - 1 <= max
    big p {1};
    int d {0};
    while (p * 10 - 1 <= hi) { p *= 10; ++d; }
    CHECK(L::digits10 == d);
    using LC = std::numeric_limits<const T>;
    CHECK(LC::is_specialized && so::to_z(LC::max()) == hi);
}

template <class T, class F>
void floats(const char* name)
{
    using L = std::numeric_limits<T>;
    using B = std::numeric_limits<F>;
    auto same = [](T a, F b) { const F x {static_cast<F>(a)}; return std::memcmp(&x, &b, sizeof(F)) == 0; };
    CHECK(L::is_specialized && L::is_iec559 && L::has_infinity && L::has_quiet_NaN && L::has_signaling_NaN && !L::is_modulo && L::is_signed && !L::is_integer && !L::is_exact);
    CHECK(L::round_style == std::round_to_nearest);
    CHECK(L::digits == B::digits && L::digits10 == B::digits10 && L::max_digits10 == B::max_digits10);
    CHECK(L::min_exponent == B::min_exponent && L::max_exponent == B::max_exponent && L::min_exponent10 == B::min_exponent10 && L::max_exponent10 == B::max_exponent10);
    CHECK(same(L::min(), B::min()));
    CHECK(same(L::max(), B::max()));
    CHECK(same(L::lowest(), -B::max()));
    CHECK(same(L::epsilon(), B::epsilon()));
    CHECK(same(L::round_error(), B::round_error()));
    CHECK(same(L::infinity(), B::infinity()));
    CHECK(same(L::denorm_min(), B::denorm_min()));
    const F q {static_cast<F>(L::quiet_NaN())};
    const F s {static_cast<F>(L::signaling_NaN())};
    CHECK(q != q);
    CHECK(s != s);
}

int main()
{
    using H = sn::recording_handler;
    ints<u8>("u8", 8, false); ints<u16>("u16", 16, false); ints<u32>("u32", 32, false); ints<u64>("u64", 64, false); ints<u128>("u128", 128, false);
    ints<i8>("i8", 8, true); ints<i16>("i16", 16, true); ints<i32>("i32", 32, true); ints<i64>("i64", 64, true); ints<i128>("i128", 128, true);
    ints<sat_u8>("sat_u8", 8, false); ints<sat_i128>("sat_i128", 128, true); ints<strict_u128>("strict_u128", 128, false); ints<strict_i16>("strict_i16", 16, true);
    ints<basic_u64<H>>("basic_u64<H>", 64, false); ints<basic_i32<H>>("basic_i32<H>", 32, true);
    floats<f32, float>("f32"); floats<f64, double>("f64"); floats<sat_f32, float>("sat_f32"); floats<sat_f64, double>("sat_f64");

    {
        const char* name {"bounded"};
        using BU = bounded_uint<10U, 20U>;
        using LU = std::numeric_limits<BU>;
        CHECK(so::to_z(static_cast<BU::basis_type>(LU::min())) == 10 && so::to_z(static_cast<BU::basis_type>(LU::max())) == 20 && LU::lowest() == LU::min());
        CHECK(LU::epsilon() == LU::min() && LU::round_error() == LU::min() && LU::infinity() == LU::min() && LU::quiet_NaN() == LU::min() && LU::signaling_NaN() == LU::min() && LU::denorm_min() == LU::min());
        CHECK(LU::digits == 8 && !LU::is_signed && LU::is_integer);
        using BI = bounded_int<-300, 200>;
        using LI = std::numeric_limits<BI>;
        CHECK(so::to_z(static_cast<BI::basis_type>(LI::min())) == -300 && so::to_z(static_cast<BI::basis_type>(LI::max())) == 200 && LI::lowest() == LI::min());
        CHECK(LI::epsilon() == LI::min() && LI::denorm_min() == LI::min() && LI::is_signed && LI::digits == 15);
        using BF = bounded_float<-1.5, 2.5>;
        using LF = std::numeric_limits<BF>;
        CHECK(static_cast<double>(LF::min()) == -1.5 && static_cast<double>(LF::max()) == 2.5 && LF::lowest() == LF::min() && LF::epsilon() == LF::min() && LF::infinity() == LF::min() && LF::quiet_NaN() == LF::min());
        CHECK(!LF::is_integer && !LF::is_exact && !LF::has_infinity && !LF::has_quiet_NaN && !LF::has_signaling_NaN && !LF::is_iec559 && !LF::is_modulo && LF::is_bounded);
        using B128 = bounded_uint<boost::int128::uint128 {1000}, boost::int128::uint128 {UINT64_MAX, UINT64_MAX}>;
        CHECK(so::to_z(static_cast<B128::basis_type>(std::numeric_limits<B128>::max())) == (big {1} << 128) - 1);
        CHECK(so::to_z(static_cast<B128::basis_type>(std::numeric_limits<B128>::min())) == 1000);
    }
    std::printf("bad=%d\n", bad);
    return bad != 0 ? 1 : 0;
}
