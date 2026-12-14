// L03-F4-03: from_X_bytes<T>(to_X_bytes(x)), the round trip of C.CONV.BYTES.3, does not compile,
// and neither does a call with a span of mutable bytes: the three from_*_bytes functions accept
// only an argument whose type is exactly std::span<const std::byte, N>.
//
// Without SN_FORM this TU is the control: the calls with std::span<const std::byte, N> (fixed and
// dynamic extent) must build, return the value, and throw std::domain_error for a wrong dynamic size.
// With -DSN_FORM=<1..3> it adds the round trip written as the composition of the two functions.
// With -DSN_FORM=<4..7> it adds one call whose argument is a std::span<std::byte, N>, a span of
// the same bytes that is not const-qualified.
// run.sh builds every variant; a variant that does not build is the violation.

#include <boost/safe_numbers.hpp>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <span>
#include <stdexcept>
#include <vector>

#include "oracle/opaque.hpp"

using namespace boost::safe_numbers;

namespace
{

// Runs f and reports whether it threw std::domain_error.
template <typename F>
bool throws_domain_error(F f)
{
    try
    {
        f();
    }
    catch (const std::domain_error&)
    {
        return true;
    }
    return false;
}

const u32 forward {UINT32_C(0x01020304)};
const u32 reversed {UINT32_C(0x04030201)};

int control()
{
    auto bad {0};
    const std::array<std::byte, 4> bytes {std::byte {0x01}, std::byte {0x02}, std::byte {0x03}, std::byte {0x04}};
    const std::span<const std::byte, 4> fixed {bytes};
    const std::span<const std::byte> dynamic {bytes};
    if (from_be_bytes<u32>(fixed) != forward || from_le_bytes<u32>(fixed) != reversed ||
        from_be_bytes<u32>(dynamic) != forward || from_le_bytes<u32>(dynamic) != reversed)
    {
        std::printf("VIOLATION: control: from_be_bytes or from_le_bytes of a span of const bytes gave a wrong value\n");
        ++bad;
    }
    const auto too_short {dynamic.first(sn::opaque(std::size_t {3}))};
    if (!throws_domain_error([&] { static_cast<void>(from_be_bytes<u32>(too_short)); }))
    {
        std::printf("VIOLATION: control: from_be_bytes<u32> of 3 bytes did not throw std::domain_error\n");
        ++bad;
    }
    return bad;
}

#ifdef SN_FORM

int probe()
{
    auto bad {0};
    const u32 x {sn::opaque(std::uint32_t {UINT32_C(0x01020304)})};
    static_cast<void>(x);
    // A receive buffer: the bytes are written first, then decoded.
    std::array<std::byte, 4> buffer {};
    for (std::size_t i {0}; i < buffer.size(); ++i)
    {
        buffer[i] = static_cast<std::byte>(sn::opaque(static_cast<unsigned>(i + 1U)));
    }
    std::vector<std::byte> heap(buffer.begin(), buffer.end());
#if SN_FORM == 1
    const char* what {"from_be_bytes<u32, 4>(to_be_bytes(x))"};
    if (from_be_bytes<u32, 4>(to_be_bytes(x)) != x)
    {
        ++bad;
    }
#elif SN_FORM == 2
    const char* what {"from_le_bytes<u32, 4>(to_le_bytes(x))"};
    if (from_le_bytes<u32, 4>(to_le_bytes(x)) != x)
    {
        ++bad;
    }
#elif SN_FORM == 3
    const char* what {"from_ne_bytes<u32, 4>(to_ne_bytes(x))"};
    if (from_ne_bytes<u32, 4>(to_ne_bytes(x)) != x)
    {
        ++bad;
    }
#elif SN_FORM == 4
    const char* what {"from_be_bytes<u32>(std::span<std::byte, 4>)"};
    const std::span<const std::byte, 4> bytes {buffer};
    if (from_be_bytes<u32>(bytes) != forward)
    {
        ++bad;
    }
#elif SN_FORM == 5
    const char* what {"from_be_bytes<u32>(std::span<std::byte>)"};
    const std::span<const std::byte> bytes {heap};
    if (from_be_bytes<u32>(bytes) != forward)
    {
        ++bad;
    }
    if (!throws_domain_error([&] { static_cast<void>(from_be_bytes<u32>(bytes.first(sn::opaque(std::size_t {3})))); }))
    {
        ++bad;
    }
#elif SN_FORM == 6
    const char* what {"from_le_bytes<u32>(std::span<std::byte, 4>)"};
    const std::span<const std::byte, 4> bytes {buffer};
    if (from_le_bytes<u32>(bytes) != reversed)
    {
        ++bad;
    }
#elif SN_FORM == 7
    const char* what {"from_ne_bytes<u32>(std::span<std::byte>)"};
    const std::span<const std::byte> bytes {heap};
    const auto want {std::endian::native == std::endian::little ? reversed : forward};
    if (from_ne_bytes<u32>(bytes) != want)
    {
        ++bad;
    }
    if (!throws_domain_error([&] { static_cast<void>(from_ne_bytes<u32>(bytes.first(sn::opaque(std::size_t {3})))); }))
    {
        ++bad;
    }
#else
#error "SN_FORM must be 1..7"
#endif
    if (bad != 0)
    {
        std::printf("VIOLATION: %s compiles but returns a wrong value or accepts a wrong size\n", what);
    }
    return bad;
}

#endif // SN_FORM

} // namespace

int main()
{
    auto bad {control()};
#ifdef SN_FORM
    bad += probe();
#endif
    return bad == 0 ? 0 : 1;
}
