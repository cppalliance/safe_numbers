// Validator scope probe for L04-F2-01 (GCC -std=c++26). Prints the text seen in each context.
#include <boost/safe_numbers.hpp>
#include <array>
#include <cstdint>
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

struct text
{
    std::array<char, 96> s {};
};

template <typename F>
constexpr auto capture(F f) -> text
{
    text t {};
    try
    {
        static_cast<void>(f());
    }
    catch (const std::domain_error& e)
    {
        const char* w {e.what()};
        for (std::size_t i {}; w[i] != '\0' && i + 1 < t.s.size(); ++i)
        {
            t.s[i] = w[i];
        }
    }
    return t;
}

struct rec_handler
{
    constexpr auto on_error(error_kind, std::uint8_t, const char* msg) const -> std::uint8_t
    {
        throw std::domain_error(msg);
    }
};
using h_u8 = basic_u8<rec_handler>;

#define ROW(NAME, CE_EXPR, RT_EXPR)                                     \
    {                                                                   \
        constexpr auto ce {capture([] { return CE_EXPR; })};            \
        const auto rt {capture([] { return RT_EXPR; })};                \
        std::printf("%-28s ce=\"%s\" rt=\"%s\"\n", NAME, ce.s.data(), rt.s.data()); \
    }

volatile std::uint8_t z8 {0};
volatile std::uint64_t z64 {0};
volatile std::int32_t zi32 {0};

int main()
{
    ROW("u8 /", u8 {std::uint8_t {7}} / u8 {std::uint8_t {0}}, u8 {std::uint8_t {7}} / u8 {std::uint8_t {z8}})
    ROW("u64 %", u64 {std::uint64_t {7}} % u64 {std::uint64_t {0}}, u64 {std::uint64_t {7}} % u64 {std::uint64_t {z64}})
    ROW("u8 /=", [] { u8 a {std::uint8_t {7}}; a /= u8 {std::uint8_t {0}}; return a; }(), [] { u8 a {std::uint8_t {7}}; a /= u8 {std::uint8_t {z8}}; return a; }())
    ROW("u8 %=", [] { u8 a {std::uint8_t {7}}; a %= u8 {std::uint8_t {0}}; return a; }(), [] { u8 a {std::uint8_t {7}}; a %= u8 {std::uint8_t {z8}}; return a; }())
    ROW("div<throw>(u8)", div<overflow_policy::throw_exception>(u8 {std::uint8_t {7}}, u8 {std::uint8_t {0}}), div<overflow_policy::throw_exception>(u8 {std::uint8_t {7}}, u8 {std::uint8_t {z8}}))
    ROW("sat_u8 /", sat_u8 {std::uint8_t {7}} / sat_u8 {std::uint8_t {0}}, sat_u8 {std::uint8_t {7}} / sat_u8 {std::uint8_t {z8}})
    ROW("handler u8 /", h_u8 {std::uint8_t {7}} / h_u8 {std::uint8_t {0}}, h_u8 {std::uint8_t {7}} / h_u8 {std::uint8_t {z8}})
    ROW("i32 / (control)", i32 {std::int32_t {7}} / i32 {std::int32_t {0}}, i32 {std::int32_t {7}} / i32 {std::int32_t {zi32}})
    return 0;
}
