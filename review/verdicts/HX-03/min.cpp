// HX-03 minimized: one arithmetic operation in a TU built with -fno-exceptions.
// Expected: the TU compiles and returns 0, because the literal result holds.
// Observed: the build stops at a raw `throw` inside the library header.
//
//   default        u8 + u8 (the case the claim names)
//   -DMIN_STRICT   strict_add(u32, u32); examples/strict_arithmetic.cpp:36 calls it
//                  "safe for -fno-exceptions environments"
//   -DMIN_CONTROL  checked_add(u8, u8); control, compiles and runs with exceptions disabled
//
// -DMIN_EXTERNAL_HANDLER drops the handlers below (gcc-noexcept links its own).

#include <boost/safe_numbers/unsigned_integers.hpp>
#include <boost/throw_exception.hpp>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>

#if defined(BOOST_NO_EXCEPTIONS) && !defined(MIN_EXTERNAL_HANDLER)

// Boost.ThrowException expects the user to define these when exceptions are disabled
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

#endif // BOOST_NO_EXCEPTIONS && !MIN_EXTERNAL_HANDLER

int main(int argc, char**)
{
    using namespace boost::safe_numbers;

    // argc is 1, so the operands are runtime values
    const auto one {static_cast<unsigned>(argc)};

#if defined(MIN_CONTROL)
    const auto r {checked_add(u8 {static_cast<std::uint8_t>(one)}, u8 {2})};
    const auto ok {r.has_value() && static_cast<std::uint8_t>(*r) == 3};
#elif defined(MIN_STRICT)
    const auto r {strict_add(u32 {static_cast<std::uint32_t>(one)}, u32 {2U})};
    const auto ok {static_cast<std::uint32_t>(r) == 3U};
#else
    const auto r {u8 {static_cast<std::uint8_t>(one)} + u8 {2}};
    const auto ok {static_cast<std::uint8_t>(r) == 3};
#endif

    if (!ok)
    {
        std::printf("VIOLATION: 1 + 2 != 3\n");
        return 1;
    }

    std::printf("ok: 1 + 2 == 3\n");
    return 0;
}
