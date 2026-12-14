// Handlers in constant evaluation: a throwing handler and a non-constexpr handler
#include <boost/safe_numbers.hpp>
#include "oracle/constexpr_probe.hpp"
#include "oracle/opaque.hpp"
#include <cstdio>
#include <stdexcept>
using namespace boost::safe_numbers;

struct throwing_handler
{
    template <typename T>
    constexpr auto on_error(const error_kind, const T, const char* msg) const -> T
    {
        throw std::range_error(msg);
    }
};
struct runtime_handler
{
    template <typename T>
    auto on_error(const error_kind, const T value, const char*) const noexcept -> T
    {
        return static_cast<T>(value + static_cast<T>(1));
    }
};
template <class H> using hu8 = basic_u8<H>;
template <class H> using hi32 = basic_i32<H>;
template <class H> using hf64 = basic_f64<H>;
template <class H> using hu128 = basic_u128<H>;

#define CHECK(expect, ...) do { constexpr bool c {SN_IS_CONSTANT(__VA_ARGS__)}; if (c != (expect)) { std::printf("UNEXPECTED: %s is%s constant\n", #__VA_ARGS__, c ? "" : " not"); ++bad; } } while (false)

int main()
{
    auto bad {0};
    // throwing handler: success inputs constant, error inputs not constant
    CHECK(true, hu8<throwing_handler> {200} + hu8<throwing_handler> {55});
    CHECK(false, hu8<throwing_handler> {200} + hu8<throwing_handler> {56});
    CHECK(false, hu8<throwing_handler> {1} - hu8<throwing_handler> {2});
    CHECK(false, hu8<throwing_handler> {16} * hu8<throwing_handler> {16});
    CHECK(false, hu8<throwing_handler> {1} / hu8<throwing_handler> {0});
    CHECK(false, hu8<throwing_handler> {1} % hu8<throwing_handler> {0});
    CHECK(false, hu8<throwing_handler> {1} << hu8<throwing_handler> {7});
    CHECK(true, hu8<throwing_handler> {1} << hu8<throwing_handler> {6});
    CHECK(false, hu8<throwing_handler> {1} >> hu8<throwing_handler> {8});
    CHECK(false, hi32<throwing_handler> {INT32_MIN} / hi32<throwing_handler> {-1});
    CHECK(false, hi32<throwing_handler> {INT32_MIN} % hi32<throwing_handler> {-1});
    CHECK(false, -hi32<throwing_handler> {INT32_MIN});
    CHECK(true, -hi32<throwing_handler> {INT32_MAX});
    CHECK(false, hi32<throwing_handler> {INT32_MAX} + hi32<throwing_handler> {1});
    CHECK(false, hi32<throwing_handler> {INT32_MIN} - hi32<throwing_handler> {1});
    CHECK(false, hf64<throwing_handler> {1.0} / hf64<throwing_handler> {0.0});
    CHECK(true, hf64<throwing_handler> {1.0} / hf64<throwing_handler> {4.0});
    // non-constexpr handler: success inputs constant, error inputs not constant
    CHECK(true, hu8<runtime_handler> {200} + hu8<runtime_handler> {55});
    CHECK(false, hu8<runtime_handler> {200} + hu8<runtime_handler> {56});
    CHECK(false, hi32<runtime_handler> {1} / hi32<runtime_handler> {0});
    CHECK(true, hi32<runtime_handler> {7} / hi32<runtime_handler> {2});

    // runtime: the throwing handler's exception reaches the caller, the runtime handler's value is used
    try
    {
        const auto r {hu8<throwing_handler> {sn::opaque(std::uint8_t {200})} + hu8<throwing_handler> {sn::opaque(std::uint8_t {56})}};
        std::printf("UNEXPECTED: no exception, %d\n", static_cast<int>(static_cast<std::uint8_t>(r)));
        ++bad;
    }
    catch (const std::range_error& e)
    {
        std::printf("runtime throwing handler: range_error \"%s\"\n", e.what());
    }
    const auto r2 {hu8<runtime_handler> {sn::opaque(std::uint8_t {200})} + hu8<runtime_handler> {sn::opaque(std::uint8_t {56})}};
    if (static_cast<std::uint8_t>(r2) != 1)
    {
        std::printf("UNEXPECTED: runtime handler result %d\n", static_cast<int>(static_cast<std::uint8_t>(r2)));
        ++bad;
    }
    std::printf("bad=%d\n", bad);
    return bad;
}
