// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// Cluster K-01 (S1): bounded to bounded conversion narrows through the target basis before
// validating. Finding HX-01; reproducer review/verdicts/HX-01/min.cpp.
// Contract C.BOUNDED.CONV.2: the target constructor throws std::domain_error when the value is
// outside [Min2, Max2]; otherwise the value is preserved.
// The review/ files are in the git history only; test/Jamfile says how to read them.

// Code after a literal or conversion that always throws is unreachable. MSVC takes the warning state
// at the end of the generated function, so this comes before the includes
#ifdef _MSC_VER
#  pragma warning(disable : 4702)
#endif

#include <boost/safe_numbers.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>

using namespace boost::safe_numbers;
using signed_wide = boost::int128::int128;
using unsigned_wide = boost::int128::uint128;

// A conversion is a constant expression only when the value is inside the target domain
template <typename From, typename To, auto Value>
struct conversion_probe
{
    static constexpr auto call() -> int
    {
        constexpr From source {typename From::basis_type{Value}};
        static_cast<void>(static_cast<To>(source));
        return 0;
    }
};

template <typename Probe>
concept constant_evaluable = requires { typename std::integral_constant<int, (Probe::call())>; };

void test_narrower_basis()
{
    // In range: the value is preserved across a narrower basis
    const bounded_uint<0U, 100000U> in_range {u32{200U}};
    const auto narrowed {static_cast<bounded_uint<0U, 255U>>(in_range)};
    BOOST_TEST_EQ(static_cast<unsigned>(static_cast<std::uint8_t>(narrowed)), 200U);

    // 65580 is outside [0, 255] and [0, 100]; the low byte (44) must not come back
    const bounded_uint<0U, 100000U> big {u32{65580U}};
    BOOST_TEST_THROWS(static_cast<void>(static_cast<bounded_uint<0U, 255U>>(big)), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(static_cast<bounded_uint<0U, 100U>>(big)), std::domain_error);

    // 2^32 + 7 is outside [0, 2^32 - 1]; a u64 basis narrowed to a u32 basis must not give 7
    const bounded_uint<0U, UINT64_C(10000000000)> huge {u64{UINT64_C(4294967303)}};
    BOOST_TEST_THROWS(static_cast<void>(static_cast<bounded_uint<0U, UINT32_C(4294967295)>>(huge)), std::domain_error);

    // Signed: 65541 is outside [-100, 100]; 200 is outside it too and must not come back as -56
    const bounded_int<-100000, 100000> signed_big {i32{65541}};
    BOOST_TEST_THROWS(static_cast<void>(static_cast<bounded_int<-100, 100>>(signed_big)), std::domain_error);
    const bounded_int<-1000, 1000> signed_mid {i16{200}};
    BOOST_TEST_THROWS(static_cast<void>(static_cast<bounded_int<-100, 100>>(signed_mid)), std::domain_error);
}

// Each target bound is accepted and the value one past it throws, from a wider basis
void test_exact_limits()
{
    using source = bounded_uint<0U, 100000U>;
    using target = bounded_uint<10U, 200U>;

    BOOST_TEST((static_cast<target>(source{u32{10U}}) == target{u8{10U}}));
    BOOST_TEST((static_cast<target>(source{u32{200U}}) == target{u8{200U}}));
    BOOST_TEST_THROWS(static_cast<void>(static_cast<target>(source{u32{9U}})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(static_cast<target>(source{u32{201U}})), std::domain_error);
    // 256 + 100 has a low byte inside the domain
    BOOST_TEST_THROWS(static_cast<void>(static_cast<target>(source{u32{356U}})), std::domain_error);

    using signed_source = bounded_int<-100000, 100000>;
    using signed_target = bounded_int<-50, 20>;

    BOOST_TEST((static_cast<signed_target>(signed_source{i32{-50}}) == signed_target{i8{-50}}));
    BOOST_TEST((static_cast<signed_target>(signed_source{i32{20}}) == signed_target{i8{20}}));
    BOOST_TEST_THROWS(static_cast<void>(static_cast<signed_target>(signed_source{i32{-51}})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(static_cast<signed_target>(signed_source{i32{21}})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(static_cast<signed_target>(signed_source{i32{-65536}})), std::domain_error);
}

// Target bounds that sit at the limits of the target basis
void test_full_range_targets()
{
    using u16_source = bounded_uint<0U, 65535U>;
    using u8_full = bounded_uint<0U, 255U>;

    BOOST_TEST((static_cast<u8_full>(u16_source{u16{255U}}) == u8_full{u8{255U}}));
    BOOST_TEST_THROWS(static_cast<void>(static_cast<u8_full>(u16_source{u16{256U}})), std::domain_error);

    using i32_source = bounded_int<INT32_MIN, INT32_MAX>;
    using i8_full = bounded_int<-128, 127>;

    BOOST_TEST((static_cast<i8_full>(i32_source{i32{-128}}) == i8_full{i8{-128}}));
    BOOST_TEST((static_cast<i8_full>(i32_source{i32{127}}) == i8_full{i8{127}}));
    BOOST_TEST_THROWS(static_cast<void>(static_cast<i8_full>(i32_source{i32{-129}})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(static_cast<i8_full>(i32_source{i32{128}})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(static_cast<i8_full>(i32_source{i32{INT32_MIN}})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(static_cast<i8_full>(i32_source{i32{INT32_MAX}})), std::domain_error);
}

// Bounds of different builtin types in one declaration, at the limit and one past it
void test_mixed_bound_types()
{
    using mixed = bounded_uint<0U, UINT64_C(10000000000)>;
    using u32_full = bounded_uint<0U, UINT32_C(4294967295)>;
    using wide_source = bounded_uint<0U, UINT64_MAX>;

    BOOST_TEST((static_cast<u32_full>(mixed{u64{UINT64_C(4294967295)}}) == u32_full{u32{UINT32_C(4294967295)}}));
    BOOST_TEST_THROWS(static_cast<void>(static_cast<u32_full>(mixed{u64{UINT64_C(4294967296)}})), std::domain_error);

    BOOST_TEST((static_cast<mixed>(wide_source{u64{UINT64_C(10000000000)}}) == mixed{u64{UINT64_C(10000000000)}}));
    BOOST_TEST_THROWS(static_cast<void>(static_cast<mixed>(wide_source{u64{UINT64_C(10000000001)}})), std::domain_error);
}

// The source basis is narrower than the target basis
void test_wider_basis()
{
    using source = bounded_uint<0U, 255U>;
    using target = bounded_uint<10U, UINT64_C(10000000000)>;

    BOOST_TEST((static_cast<target>(source{u8{10U}}) == target{u64{UINT64_C(10)}}));
    BOOST_TEST((static_cast<target>(source{u8{255U}}) == target{u64{UINT64_C(255)}}));
    BOOST_TEST_THROWS(static_cast<void>(static_cast<target>(source{u8{9U}})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(static_cast<bounded_uint<1000U, 2000U>>(source{u8{255U}})), std::domain_error);

    using signed_source = bounded_int<-100, 100>;
    using signed_target = bounded_int<-100, INT64_C(100000000000)>;

    BOOST_TEST((static_cast<signed_target>(signed_source{i8{-100}}) == signed_target{i64{INT64_C(-100)}}));
    BOOST_TEST((static_cast<signed_target>(signed_source{i8{100}}) == signed_target{i64{INT64_C(100)}}));
    BOOST_TEST_THROWS(static_cast<void>(static_cast<bounded_int<-99, 100000>>(signed_source{i8{-100}})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(static_cast<bounded_int<1000, 2000>>(signed_source{i8{100}})), std::domain_error);
}

// Equal basis widths
void test_equal_basis()
{
    using source = bounded_uint<0U, 100000U>;
    using target = bounded_uint<70000U, 90000U>;

    BOOST_TEST((static_cast<target>(source{u32{70000U}}) == target{u32{70000U}}));
    BOOST_TEST((static_cast<target>(source{u32{90000U}}) == target{u32{90000U}}));
    BOOST_TEST_THROWS(static_cast<void>(static_cast<target>(source{u32{69999U}})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(static_cast<target>(source{u32{90001U}})), std::domain_error);

    using signed_source = bounded_int<-100, 100>;
    using signed_target = bounded_int<-20, 20>;

    BOOST_TEST((static_cast<signed_target>(signed_source{i8{-20}}) == signed_target{i8{-20}}));
    BOOST_TEST((static_cast<signed_target>(signed_source{i8{20}}) == signed_target{i8{20}}));
    BOOST_TEST_THROWS(static_cast<void>(static_cast<signed_target>(signed_source{i8{-21}})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(static_cast<signed_target>(signed_source{i8{21}})), std::domain_error);
}

// 128-bit bases on either side
void test_128_bit()
{
    constexpr auto u128_max {(std::numeric_limits<unsigned_wide>::max)()};
    constexpr auto two_64 {unsigned_wide{1U, 0U}};

    using u128_source = bounded_uint<0U, u128_max>;
    using u64_full = bounded_uint<0U, UINT64_MAX>;
    using u8_full = bounded_uint<0U, 255U>;

    BOOST_TEST((static_cast<u64_full>(u128_source{u128{unsigned_wide{UINT64_MAX}}}) == u64_full{u64{UINT64_MAX}}));
    BOOST_TEST_THROWS(static_cast<void>(static_cast<u64_full>(u128_source{u128{two_64}})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(static_cast<u8_full>(u128_source{u128{unsigned_wide{1U, 7U}}})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(static_cast<u8_full>(u128_source{u128{u128_max}})), std::domain_error);

    BOOST_TEST((static_cast<u128_source>(u64_full{u64{UINT64_MAX}}) == u128_source{u128{unsigned_wide{UINT64_MAX}}}));
    BOOST_TEST_THROWS(static_cast<void>(static_cast<bounded_uint<two_64, u128_max>>(u64_full{u64{UINT64_MAX}})), std::domain_error);
    BOOST_TEST((static_cast<bounded_uint<two_64, u128_max>>(u128_source{u128{two_64}}) ==
                bounded_uint<two_64, u128_max>{u128{two_64}}));
    BOOST_TEST_THROWS(static_cast<void>(static_cast<bounded_uint<two_64, u128_max>>(u128_source{u128{unsigned_wide{UINT64_MAX}}})), std::domain_error);

    constexpr auto i128_min {(std::numeric_limits<signed_wide>::min)()};
    constexpr auto i128_max {(std::numeric_limits<signed_wide>::max)()};

    using i128_source = bounded_int<i128_min, i128_max>;
    using i64_full = bounded_int<INT64_MIN, INT64_MAX>;

    const auto i64_low {signed_wide{INT64_MIN}};
    const auto i64_high {signed_wide{INT64_MAX}};

    BOOST_TEST((static_cast<i64_full>(i128_source{i128{i64_low}}) == i64_full{i64{INT64_MIN}}));
    BOOST_TEST((static_cast<i64_full>(i128_source{i128{i64_high}}) == i64_full{i64{INT64_MAX}}));
    BOOST_TEST_THROWS(static_cast<void>(static_cast<i64_full>(i128_source{i128{i64_low - signed_wide{1}}})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(static_cast<i64_full>(i128_source{i128{i64_high + signed_wide{1}}})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(static_cast<bounded_int<-100, 100>>(i128_source{i128{i128_min}})), std::domain_error);
    BOOST_TEST_THROWS(static_cast<void>(static_cast<bounded_int<-100, 100>>(i128_source{i128{i128_max}})), std::domain_error);

    BOOST_TEST((static_cast<i128_source>(i64_full{i64{INT64_MIN}}) == i128_source{i128{i64_low}}));
    BOOST_TEST_THROWS(static_cast<void>(static_cast<bounded_int<0, i128_max>>(i64_full{i64{-1}})), std::domain_error);
}

// Constant evaluation: in domain converts, out of domain is not a constant expression
void test_constant_evaluation()
{
    using u32_source = bounded_uint<0U, 100000U>;
    using u8_target = bounded_uint<0U, 255U>;

    static_assert(static_cast<u8_target>(u32_source{u32{200U}}) == u8_target{u8{200U}});
    static_assert(constant_evaluable<conversion_probe<u32_source, u8_target, std::uint32_t{255}>>);
    static_assert(!constant_evaluable<conversion_probe<u32_source, u8_target, std::uint32_t{256}>>);
    static_assert(!constant_evaluable<conversion_probe<u32_source, u8_target, std::uint32_t{65580}>>);

    using i32_source = bounded_int<-100000, 100000>;
    using i8_target = bounded_int<-100, 100>;

    static_assert(static_cast<i8_target>(i32_source{i32{-100}}) == i8_target{i8{-100}});
    static_assert(constant_evaluable<conversion_probe<i32_source, i8_target, std::int32_t{100}>>);
    static_assert(!constant_evaluable<conversion_probe<i32_source, i8_target, std::int32_t{101}>>);
    static_assert(!constant_evaluable<conversion_probe<i32_source, i8_target, std::int32_t{-101}>>);
    static_assert(!constant_evaluable<conversion_probe<i32_source, i8_target, std::int32_t{65541}>>);
}

int main()
{
    test_narrower_basis();
    test_exact_limits();
    test_full_range_targets();
    test_mixed_bound_types();
    test_wider_basis();
    test_equal_basis();
    test_128_bit();
    test_constant_evaluation();

    return boost::report_errors();
}
