// Copyright 2026 Matt Borland
// Distributed under the Boost Software License, Version 1.0.
// https://www.boost.org/LICENSE_1_0.txt
//
// The macros of detail/compile_assert.hpp behave the same with the checks on and off. Built with and
// without BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT in an optimized build; every check here passes.

#include <boost/safe_numbers/detail/compile_assert.hpp>
#include <boost/core/lightweight_test.hpp>
#include <cstdint>
#include <type_traits>

// Without the define nothing is active, on MSVC too
#if !defined(BOOST_SAFE_NUMBERS_ENABLE_COMPILE_ASSERT) && defined(BOOST_SAFE_NUMBERS_COMPILE_ASSERT_ACTIVE)
#error "BOOST_SAFE_NUMBERS_COMPILE_ASSERT_ACTIVE is defined with the feature off"
#endif

namespace {

int values[3] {1, 2, 3};
int calls {0};
int made {0};
int destroyed {0};

// A move only pointer like class. It points at static storage, which every build knows is not null
struct handle
{
    int* target;

    explicit handle(int* const pointer) noexcept : target {pointer} { ++made; }
    handle(handle&& other) noexcept : target {other.target} { ++made; }
    handle(const handle&) = delete;
    ~handle() { ++destroyed; }

    explicit operator bool() const noexcept { return target != nullptr; }
    auto operator*() const noexcept -> int& { return *target; }
};

auto address() -> int*
{
    ++calls;
    return &values[0];
}

auto owner() -> handle
{
    ++calls;
    return handle {&values[2]};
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

    // A type without linkage is an operand like any other
    struct local_type { int value; };
    local_type item {6};
    local_type* item_pointer {&item};
    BOOST_TEST_EQ(BOOST_SAFE_NUMBERS_COMPILE_ASSERT_NEVER_NULL(item_pointer)->value, 6);
    BOOST_TEST_EQ(BOOST_SAFE_NUMBERS_COMPILE_ASSERT_PTR(true, item_pointer)->value, 6);
}

// Each expression macro is one operand of the expression around it
void test_grouping()
{
    BOOST_TEST_EQ(BOOST_SAFE_NUMBERS_COMPILE_ASSERT_SCALAR(true, 1 + 2) * 3, 9);
    BOOST_TEST_EQ(BOOST_SAFE_NUMBERS_COMPILE_ASSERT_PTR(true, values + 1)[1], 3);

    int* pointer {values};
    BOOST_TEST_EQ(BOOST_SAFE_NUMBERS_COMPILE_ASSERT_NEVER_NULL(pointer + 1)[1], 3);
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

    // A class temporary is made once and every object made is destroyed once
    calls = 0;
    {
        const auto result_handle {BOOST_SAFE_NUMBERS_COMPILE_ASSERT_NEVER_NULL(owner())};
        BOOST_TEST_EQ(*result_handle, 3);
        BOOST_TEST_EQ(calls, 1);
    }
    BOOST_TEST_EQ(made, destroyed);

    // An lvalue operand is not copied
    const handle kept {&values[1]};
    BOOST_TEST_EQ(*BOOST_SAFE_NUMBERS_COMPILE_ASSERT_NEVER_NULL(kept), 2);
}

} // namespace

int main()
{
    test_operand_type();
    test_grouping();
    test_single_evaluation();

    return boost::report_errors();
}
