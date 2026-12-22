// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// The macros of detail/compile_assert.hpp behave the same with the checks on and off. Built with and
// without BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT in an optimized build; every check here passes.

#include <boost/safe_numbers/detail/compile_assert.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cstdint>
#include <memory>
#include <type_traits>

// Without the define nothing is active, on MSVC too
#if !defined(BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT) && defined(BOOST_SAFE_NUMBERS_COMPILE_ASSERT_ACTIVE)
#error "BOOST_SAFE_NUMBERS_COMPILE_ASSERT_ACTIVE is defined with the feature off"
#endif

namespace {

int values[3] {1, 2, 3};
int calls {0};

auto address() -> int*
{
    ++calls;
    return &values[0];
}

auto owner() -> std::unique_ptr<int>
{
    ++calls;
    return std::make_unique<int>(9);
}

// Each expression macro gives back its operand with its own type
void test_operand_type()
{
    int local {4};
    int* pointer {&local};
    const char* const text {"abc"};
    const std::uint8_t byte {200U};

    static_assert(std::is_same_v<std::remove_cvref_t<decltype(BOOST_SAFE_NUMBERS_COMPILE_ASSERT_NEVER_NULL(pointer))>, int*>);
    static_assert(std::is_same_v<std::remove_cvref_t<decltype(BOOST_SAFE_NUMBERS_COMPILE_ASSERT_PTR(true, text))>, const char*>);
    static_assert(std::is_same_v<std::remove_cvref_t<decltype(BOOST_SAFE_NUMBERS_COMPILE_ASSERT_SCALAR(true, byte))>, std::uint8_t>);

    int* const same {BOOST_SAFE_NUMBERS_COMPILE_ASSERT_NEVER_NULL(pointer)};
    const char* const same_text {BOOST_SAFE_NUMBERS_COMPILE_ASSERT_PTR(sizeof(int) >= 2, text)};
    const std::uint8_t same_byte {BOOST_SAFE_NUMBERS_COMPILE_ASSERT_SCALAR(sizeof(int) >= 2, byte)};

    BOOST_TEST_EQ(*same, 4);
    BOOST_TEST_EQ(same_text, text);
    BOOST_TEST_EQ(same_byte, byte);
}

// NEVER_NULL evaluates its operand once
void test_single_evaluation()
{
    int* pointer {values};
    int* const before {BOOST_SAFE_NUMBERS_COMPILE_ASSERT_NEVER_NULL(pointer++)};
    BOOST_TEST_EQ(before, &values[0]);
    BOOST_TEST_EQ(pointer, &values[1]);

    calls = 0;
    int* const result {BOOST_SAFE_NUMBERS_COMPILE_ASSERT_NEVER_NULL(address())};
    BOOST_TEST_EQ(result, &values[0]);
    BOOST_TEST_EQ(calls, 1);

    // A class temporary is made once and destroyed once
    calls = 0;
    const auto made {BOOST_SAFE_NUMBERS_COMPILE_ASSERT_NEVER_NULL(owner())};
    BOOST_TEST_EQ(*made, 9);
    BOOST_TEST_EQ(calls, 1);

    // An lvalue operand is not copied
    const auto kept {std::make_unique<int>(5)};
    BOOST_TEST_EQ(*BOOST_SAFE_NUMBERS_COMPILE_ASSERT_NEVER_NULL(kept), 5);
}

} // namespace

int main()
{
    test_operand_type();
    test_single_evaluation();

    return boost::report_errors();
}
