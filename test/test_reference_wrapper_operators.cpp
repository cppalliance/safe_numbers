// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt

// Same-type operators are hidden friends, so a std::reference_wrapper operand
// converts implicitly and ADL still finds the operator through the template argument.

#include <boost/core/lightweight_test.hpp>

#include <boost/safe_numbers.hpp>

#include <cstdint>
#include <functional>
#include <stdexcept>
#include <type_traits>

using namespace boost::safe_numbers;

// Checks every ref and cref combination of lhs and rhs for one binary operator
#define BOOST_SAFE_NUMBERS_TEST_REF_BINARY(OP, LHS, RHS)                            \
    do                                                                              \
    {                                                                               \
        auto l {LHS};                                                               \
        auto r {RHS};                                                               \
        const auto expected {l OP r};                                               \
        BOOST_TEST((std::ref(l) OP r) == expected);                                 \
        BOOST_TEST((l OP std::ref(r)) == expected);                                 \
        BOOST_TEST((std::ref(l) OP std::ref(r)) == expected);                       \
        BOOST_TEST((std::cref(l) OP r) == expected);                                \
        BOOST_TEST((l OP std::cref(r)) == expected);                                \
        BOOST_TEST((std::cref(l) OP std::cref(r)) == expected);                     \
        BOOST_TEST((std::ref(l) OP std::cref(r)) == expected);                      \
        BOOST_TEST((std::cref(l) OP std::ref(r)) == expected);                      \
    } while (false)

template <typename T>
void test_comparisons(const T small_value, const T large_value)
{
    auto a {small_value};
    auto b {large_value};
    auto a2 {small_value};

    BOOST_TEST(std::ref(a) == a2);
    BOOST_TEST(a == std::ref(a2));
    BOOST_TEST(std::ref(a) == std::ref(a2));
    BOOST_TEST(std::cref(a) == std::cref(a2));

    BOOST_TEST(std::ref(a) != b);
    BOOST_TEST(a != std::ref(b));
    BOOST_TEST(std::ref(a) != std::ref(b));

    BOOST_TEST(std::ref(a) < b);
    BOOST_TEST(a < std::ref(b));
    BOOST_TEST(std::ref(a) < std::ref(b));

    BOOST_TEST(std::ref(a) <= a2);
    BOOST_TEST(a <= std::ref(b));
    BOOST_TEST(std::ref(a) <= std::ref(b));

    BOOST_TEST(std::ref(b) > a);
    BOOST_TEST(b > std::ref(a));
    BOOST_TEST(std::ref(b) > std::ref(a));

    BOOST_TEST(std::ref(b) >= b);
    BOOST_TEST(b >= std::ref(a));
    BOOST_TEST(std::ref(b) >= std::ref(a));

    BOOST_TEST(!(std::ref(b) < a));
    BOOST_TEST(!(std::ref(a) > std::ref(b)));
}

template <typename T>
void test_arithmetic(const T lhs_value, const T rhs_value)
{
    BOOST_SAFE_NUMBERS_TEST_REF_BINARY(+, lhs_value, rhs_value);
    BOOST_SAFE_NUMBERS_TEST_REF_BINARY(-, lhs_value, rhs_value);
    BOOST_SAFE_NUMBERS_TEST_REF_BINARY(*, lhs_value, rhs_value);
    BOOST_SAFE_NUMBERS_TEST_REF_BINARY(/, lhs_value, rhs_value);
}

template <typename T>
void test_modulo(const T lhs_value, const T rhs_value)
{
    BOOST_SAFE_NUMBERS_TEST_REF_BINARY(%, lhs_value, rhs_value);
}

template <typename T>
void test_bitwise(const T lhs_value, const T rhs_value)
{
    BOOST_SAFE_NUMBERS_TEST_REF_BINARY(&, lhs_value, rhs_value);
    BOOST_SAFE_NUMBERS_TEST_REF_BINARY(|, lhs_value, rhs_value);
    BOOST_SAFE_NUMBERS_TEST_REF_BINARY(^, lhs_value, rhs_value);
}

template <typename T>
void test_shifts(const T lhs_value, const T rhs_value)
{
    BOOST_SAFE_NUMBERS_TEST_REF_BINARY(<<, lhs_value, rhs_value);
    BOOST_SAFE_NUMBERS_TEST_REF_BINARY(>>, lhs_value, rhs_value);
}

void test_u8()
{
    test_arithmetic(u8{20}, u8{5});
    test_modulo(u8{100}, u8{7});
    test_bitwise(u8{0b1100'1100U}, u8{0b1010'1010U});
    test_shifts(u8{3}, u8{2});
    test_comparisons(u8{1}, u8{2});

    // Wrapper operands keep the checked behavior
    u8 big {200};
    u8 one {100};
    BOOST_TEST_THROWS((void)(std::ref(big) + one), std::overflow_error);
    BOOST_TEST_THROWS((void)(big + std::ref(one)), std::overflow_error);
    BOOST_TEST_THROWS((void)(std::ref(one) - big), std::underflow_error);
    u8 zero {0};
    BOOST_TEST_THROWS((void)(std::ref(one) / std::ref(zero)), std::domain_error);
}

void test_u64_u32()
{
    test_arithmetic(u32{1000}, u32{10});
    test_bitwise(u32{0xF0F0U}, u32{0x0FF0U});
    test_arithmetic(u64{1000}, u64{10});
    test_comparisons(u64{1}, u64{2});
}

void test_i32()
{
    test_arithmetic(i32{100}, i32{-5});
    test_modulo(i32{100}, i32{7});
    test_comparisons(i32{-1}, i32{2});

    i32 big {2'000'000'000};
    i32 two {2'000'000'000};
    BOOST_TEST_THROWS((void)(std::ref(big) + two), std::overflow_error);
    BOOST_TEST_THROWS((void)(big * std::ref(two)), std::overflow_error);
}

void test_f32()
{
    test_arithmetic(f32{6.0F}, f32{1.5F});
    test_comparisons(f32{1.0F}, f32{2.0F});

    f32 inf_a {3.0e38F};
    f32 inf_b {3.0e38F};
    BOOST_TEST_THROWS((void)(std::ref(inf_a) + inf_b), std::overflow_error);
}

void test_f64()
{
    test_arithmetic(f64{6.0}, f64{1.5});
    test_comparisons(f64{1.0}, f64{2.0});
}

void test_saturating()
{
    sat_u8 a {250};
    sat_u8 b {10};
    BOOST_TEST(std::ref(a) + b == sat_u8{255});
    BOOST_TEST(a + std::ref(b) == sat_u8{255});
    BOOST_TEST(std::ref(a) + std::ref(b) == sat_u8{255});
    BOOST_TEST(std::ref(b) - a == sat_u8{0});
    BOOST_TEST(std::ref(a) * std::ref(b) == sat_u8{255});
}

void test_bounded_uint()
{
    using bu = bounded_uint<0U, 100U>;

    test_arithmetic(bu{u8{20}}, bu{u8{4}});
    test_modulo(bu{u8{40}}, bu{u8{7}});
    test_comparisons(bu{u8{1}}, bu{u8{2}});

    bu a {u8{90}};
    bu b {u8{20}};
    BOOST_TEST_THROWS((void)(std::ref(a) + b), std::domain_error);
    BOOST_TEST_THROWS((void)(a + std::ref(b)), std::domain_error);
}

void test_bounded_int()
{
    using bi = bounded_int<-50, 50>;

    test_arithmetic(bi{i8{10}}, bi{i8{-4}});
    test_comparisons(bi{i8{-1}}, bi{i8{2}});

    bi a {i8{40}};
    bi b {i8{40}};
    BOOST_TEST_THROWS((void)(std::ref(a) + b), std::domain_error);
}

#if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT

void test_bounded_float()
{
    using bf = bounded_float<-100.0F, 100.0F>;

    test_arithmetic(bf{f32{6.0F}}, bf{f32{1.5F}});
    test_comparisons(bf{f32{1.0F}}, bf{f32{2.0F}});

    bf a {f32{90.0F}};
    bf b {f32{20.0F}};
    BOOST_TEST_THROWS((void)(std::ref(a) + b), std::domain_error);
}

#endif

// Free variables for the constexpr checks: reference_wrapper needs static storage here
constexpr u8 ce_u8_a {20};
constexpr u8 ce_u8_b {4};
constexpr i32 ce_i32_a {-20};
constexpr i32 ce_i32_b {4};
constexpr f32 ce_f32_a {6.0F};
constexpr f32 ce_f32_b {1.5F};

void test_constexpr()
{
    static_assert(std::cref(ce_u8_a) + ce_u8_b == u8{24}, "u8 add");
    static_assert(ce_u8_a - std::cref(ce_u8_b) == u8{16}, "u8 sub");
    static_assert(std::cref(ce_u8_a) * std::cref(ce_u8_b) == u8{80}, "u8 mul");
    static_assert(std::cref(ce_u8_a) / ce_u8_b == u8{5}, "u8 div");
    static_assert((std::cref(ce_u8_a) & ce_u8_b) == u8{4}, "u8 and");
    static_assert((ce_u8_a | std::cref(ce_u8_b)) == u8{20}, "u8 or");
    static_assert((std::cref(ce_u8_a) ^ std::cref(ce_u8_b)) == u8{16}, "u8 xor");
    static_assert(std::cref(ce_u8_b) < ce_u8_a, "u8 lt");

    static_assert(std::cref(ce_i32_a) + ce_i32_b == i32{-16}, "i32 add");
    static_assert(ce_i32_a * std::cref(ce_i32_b) == i32{-80}, "i32 mul");
    static_assert(std::cref(ce_i32_a) < std::cref(ce_i32_b), "i32 lt");

    static_assert(std::cref(ce_f32_a) + ce_f32_b == f32{7.5F}, "f32 add");
    static_assert(ce_f32_a / std::cref(ce_f32_b) == f32{4.0F}, "f32 div");
    static_assert(std::cref(ce_f32_b) < ce_f32_a, "f32 lt");
}

void test_hidden_friend_properties()
{
    // The operators are reachable without naming the namespace
    static_assert(std::is_same_v<decltype(std::declval<u8>() + std::declval<u8>()), u8>);
    static_assert(std::is_same_v<decltype(std::declval<std::reference_wrapper<u8>>() + std::declval<u8>()), u8>);
    static_assert(std::is_same_v<decltype(std::declval<std::reference_wrapper<const i32>>() * std::declval<std::reference_wrapper<i32>>()), i32>);
    static_assert(std::is_same_v<decltype(std::declval<f32>() - std::declval<std::reference_wrapper<f32>>()), f32>);
}

int main()
{
    test_u8();
    test_u64_u32();
    test_i32();
    test_f32();
    test_f64();
    test_saturating();
    test_bounded_uint();
    test_bounded_int();

    #if BOOST_SAFE_NUMBERS_HAS_BOUNDED_FLOAT
    test_bounded_float();
    #endif

    test_constexpr();
    test_hidden_friend_properties();

    return boost::report_errors();
}
