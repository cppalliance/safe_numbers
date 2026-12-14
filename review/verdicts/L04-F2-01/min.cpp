// L04-F2-01 minimized (validator). No harness headers.
//
// Build modes:
//   -DMIN_CE=1   constexpr u8 / u8 by zero: must fail to build (diagnostic is inspected by min.sh)
//   -DMIN_CE=2   constexpr u32 % u32 by zero: must fail to build
//   -DMIN_CE=3   control, constexpr u8 + u8 overflow: must fail to build
//   -DMIN_CXX26  GCC -std=c++26: catch the exception inside a constant expression
//   (none)       runtime what() against the literal texts of C.UINT.TABLE.1

#include <boost/safe_numbers.hpp>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <stdexcept>

using boost::safe_numbers::u8;
using boost::safe_numbers::u32;

#if defined(MIN_CE)

#if MIN_CE == 1
constexpr auto failing {u8 {std::uint8_t {1}} / u8 {std::uint8_t {0}}};
#elif MIN_CE == 2
constexpr auto failing {u32 {std::uint32_t {1}} % u32 {std::uint32_t {0}}};
#else
constexpr auto failing {u8 {std::uint8_t {255}} + u8 {std::uint8_t {1}}};
#endif

int main()
{
    return 0;
}

#elif defined(MIN_CXX26)

// Returns true when f() throws std::domain_error whose what() equals expected
template <typename F>
constexpr auto throws_text(F f, const char* expected) -> bool
{
    try
    {
        static_cast<void>(f());
    }
    catch (const std::domain_error& e)
    {
        const char* w {e.what()};
        std::size_t i {};
        while (w[i] != '\0' && expected[i] != '\0' && w[i] == expected[i])
        {
            ++i;
        }
        return w[i] == '\0' && expected[i] == '\0';
    }
    return false;
}

constexpr auto div_zero {[] { return u8 {std::uint8_t {1}} / u8 {std::uint8_t {0}}; }};
constexpr auto mod_zero {[] { return u32 {std::uint32_t {1}} % u32 {std::uint32_t {0}}; }};

// What constant evaluation delivers today
static_assert(throws_text(div_zero, "Unsigned division by zero"));
static_assert(throws_text(mod_zero, "Unsigned modulo by zero"));

int main()
{
    constexpr bool ce_div {throws_text(div_zero, "Unsigned u8 division by zero")};
    constexpr bool ce_mod {throws_text(mod_zero, "Unsigned u32 modulo by zero")};
    int bad {};
    if (!ce_div)
    {
        std::printf("VIOLATION: constant-evaluated u8 / 0: what() is not \"Unsigned u8 division by zero\"\n");
        ++bad;
    }
    if (!ce_mod)
    {
        std::printf("VIOLATION: constant-evaluated u32 %% 0: what() is not \"Unsigned u32 modulo by zero\"\n");
        ++bad;
    }
    return bad != 0 ? 1 : 0;
}

#else

int main()
{
    volatile std::uint8_t z8 {0};
    volatile std::uint32_t z32 {0};
    int bad {};

    try
    {
        static_cast<void>(u8 {std::uint8_t {1}} / u8 {std::uint8_t {z8}});
        std::printf("SETUP: u8 / 0 did not throw\n");
        return 2;
    }
    catch (const std::domain_error& e)
    {
        std::printf("runtime u8 / 0: \"%s\"\n", e.what());
        if (std::strcmp(e.what(), "Unsigned u8 division by zero") != 0)
        {
            ++bad;
        }
    }

    try
    {
        static_cast<void>(u32 {std::uint32_t {1}} % u32 {std::uint32_t {z32}});
        std::printf("SETUP: u32 %% 0 did not throw\n");
        return 2;
    }
    catch (const std::domain_error& e)
    {
        std::printf("runtime u32 %% 0: \"%s\"\n", e.what());
        if (std::strcmp(e.what(), "Unsigned u32 modulo by zero") != 0)
        {
            ++bad;
        }
    }

    // Nonzero here means the runtime side is the one that departs from the table
    return bad != 0 ? 3 : 0;
}

#endif
