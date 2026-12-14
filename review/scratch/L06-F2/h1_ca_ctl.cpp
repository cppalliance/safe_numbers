// H1 controls: the same shapes without a bounded type
#include <boost/safe_numbers.hpp>
#include "oracle/opaque.hpp"
#include <cstdio>
#include <stdexcept>

using namespace boost::safe_numbers;

template <typename F>
int run(const char* name, F f)
{
    try
    {
        f();
        std::printf("%s: no throw\n", name);
    }
    catch (const std::exception& e)
    {
        std::printf("%s: threw %s\n", name, e.what());
    }
    return 0;
}

int main()
{
#if CASE == 1   // plain u32 count, range from a user comparison
    const u32 c {sn::opaque(std::uint32_t{45})};
    const u32 x {sn::opaque(std::uint32_t{1})};
    if (c >= u32{40U})
    {
        run("shl_plain_range", [&] { return x << c; });
    }
#elif CASE == 2 // plain u32 count, no range knowledge
    const u32 c {sn::opaque(std::uint32_t{45})};
    const u32 x {sn::opaque(std::uint32_t{1})};
    run("shl_plain", [&] { return x << c; });
#elif CASE == 3 // bounded count whose domain straddles the width: [20, 50]
    const bounded_uint<20U, 50U> c {sn::opaque(static_cast<std::uint8_t>(45))};
    const u32 x {sn::opaque(std::uint32_t{1})};
    run("shl_straddle", [&] { return x << static_cast<u32>(c); });
#elif CASE == 4 // bounded count inside the width: [1, 31], value 1
    const bounded_uint<1U, 31U> c {sn::opaque(static_cast<std::uint8_t>(5))};
    const u32 x {sn::opaque(std::uint32_t{1})};
    run("shl_inside", [&] { return x << static_cast<u32>(c); });
#elif CASE == 5 // saturating shift on the always-failing domain: exempt policy
    const bounded_uint<40U, 50U> c {sn::opaque(static_cast<std::uint8_t>(45))};
    const u32 x {sn::opaque(std::uint32_t{1})};
    run("sat_shl", [&] { return saturating_shl(x, static_cast<u32>(c)); });
#elif CASE == 6 // checked shift on the always-failing domain: exempt policy
    const bounded_uint<40U, 50U> c {sn::opaque(static_cast<std::uint8_t>(45))};
    const u32 x {sn::opaque(std::uint32_t{1})};
    run("checked_shl", [&] { return checked_shl(x, static_cast<u32>(c)).has_value(); });
#endif
    return 0;
}
