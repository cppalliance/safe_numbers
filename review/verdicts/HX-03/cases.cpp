// HX-03 validator probe: one expression per build, selected with -DCASE=n.
// Every case uses runtime operands (argc) and returns 0 when the literal expected value holds.

#include <boost/safe_numbers.hpp>
#include <boost/throw_exception.hpp>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>

#ifdef BOOST_NO_EXCEPTIONS
namespace boost
{
void throw_exception(const std::exception& e)
{
    std::printf("EXCEPTION: %s\n", e.what());
    std::abort();
}
void throw_exception(const std::exception& e, const boost::source_location&)
{
    std::printf("EXCEPTION: %s\n", e.what());
    std::abort();
}
} // namespace boost
#endif

using namespace boost::safe_numbers;

int main(int argc, char**)
{
    const auto one {static_cast<unsigned>(argc)}; // 1 at runtime
    bool ok {false};
#if CASE == 1
    const auto r {u8 {static_cast<std::uint8_t>(one)} + u8 {2}};
    ok = static_cast<std::uint8_t>(r) == 3;
#elif CASE == 2
    const auto r {sat_u8 {static_cast<std::uint8_t>(249U + one)} + sat_u8 {10}};
    ok = static_cast<std::uint8_t>(r) == 255;
#elif CASE == 3
    const auto r {strict_u32 {static_cast<std::uint32_t>(one)} + strict_u32 {2U}};
    ok = static_cast<std::uint32_t>(r) == 3U;
#elif CASE == 4
    const auto r {i32 {-6 * static_cast<std::int32_t>(one)} * i32 {7}};
    ok = static_cast<std::int32_t>(r) == -42;
#elif CASE == 5
    const auto r {f64 {84.0 * static_cast<double>(one)} / f64 {2.0}};
    ok = static_cast<double>(r) == 42.0;
#elif CASE == 6
    const auto r {saturating_add(u8 {static_cast<std::uint8_t>(249U + one)}, u8 {10})};
    ok = static_cast<std::uint8_t>(r) == 255;
#elif CASE == 7
    const auto r {strict_add(u32 {static_cast<std::uint32_t>(one)}, u32 {2U})};
    ok = static_cast<std::uint32_t>(r) == 3U;
#elif CASE == 8
    const auto r {checked_add(u8 {static_cast<std::uint8_t>(249U + one)}, u8 {10})};
    ok = !r.has_value();
#elif CASE == 9
    const auto r {overflowing_add(u8 {static_cast<std::uint8_t>(249U + one)}, u8 {10})};
    ok = static_cast<std::uint8_t>(r.first) == 4 && r.second;
#elif CASE == 10
    // Control: construction, comparison and conversion only
    const u16 a {static_cast<std::uint16_t>(one)};
    ok = a == u16 {1} && a < u16 {2} && static_cast<std::uint16_t>(a) == 1;
#elif CASE == 11
    // Control: header inclusion only
    ok = one == 1U;
#elif CASE == 12
    const auto r {strict_sub(u32 {static_cast<std::uint32_t>(one)}, u32 {1U})};
    ok = static_cast<std::uint32_t>(r) == 0U;
#elif CASE == 13
    const auto r {strict_mul(u32 {static_cast<std::uint32_t>(one)}, u32 {7U})};
    ok = static_cast<std::uint32_t>(r) == 7U;
#elif CASE == 14
    const auto r {strict_div(u32 {static_cast<std::uint32_t>(one)}, u32 {1U})};
    ok = static_cast<std::uint32_t>(r) == 1U;
#elif CASE == 15
    const auto r {strict_mod(u32 {static_cast<std::uint32_t>(one)}, u32 {1U})};
    ok = static_cast<std::uint32_t>(r) == 0U;
#elif CASE == 16
    const auto r {saturating_sub(u8 {static_cast<std::uint8_t>(one)}, u8 {10})};
    ok = static_cast<std::uint8_t>(r) == 0;
#elif CASE == 17
    const auto r {saturating_mul(u8 {static_cast<std::uint8_t>(99U + one)}, u8 {10})};
    ok = static_cast<std::uint8_t>(r) == 255;
#elif CASE == 18
    const auto r {strict_add(i32 {static_cast<std::int32_t>(one)}, i32 {2})};
    ok = static_cast<std::int32_t>(r) == 3;
#elif CASE == 19
    const auto r {saturating_add(i8 {static_cast<std::int8_t>(119 + static_cast<int>(one))}, i8 {10})};
    ok = static_cast<std::int8_t>(r) == 127;
#elif CASE == 20
    const auto r {checked_div(u8 {static_cast<std::uint8_t>(one)}, u8 {0})};
    ok = !r.has_value();
#elif CASE == 21
    // Control: narrowing conversion of a value that fits
    const u16 a {static_cast<std::uint16_t>(199U + one)};
    ok = static_cast<std::uint8_t>(a) == 200;
#else
#error "set -DCASE=n"
#endif
    if (!ok)
    {
        std::printf("VIOLATION: case %d returned a wrong value\n", CASE);
        return 1;
    }
    std::printf("ok: case %d\n", CASE);
    return 0;
}
